#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
#
# On-arc helper: train provisional FSIFT .dbow2 and briefly smoke-load it in
# the SIFT Collab server (and optionally tracker). Run from a machine with
# SSH multiplex to arc already open, or paste onto arc and execute locally.
#
# Usage (on arc):
#   bash arc_train_and_smoke.sh
# Env overrides:
#   IMAGES_DIR  VOCAB_OUT  COLLAB_SRC  COLLAB_WS  DBOW2_PREFIX  SYSROOT
set -euo pipefail

IMAGES_DIR="${IMAGES_DIR:-${HOME}/work/datasets/vocab_images}"
VOCAB_OUT="${VOCAB_OUT:-${HOME}/work/vocab/sift_vocab.dbow2}"
COLLAB_SRC="${COLLAB_SRC:-${HOME}/work/robotics-ai-suite/src/components/collaborative-slam}"
COLLAB_WS="${COLLAB_WS:-${HOME}/work/collab_ws}"
DBOW2_PREFIX="${DBOW2_PREFIX:-${HOME}/work/install/dbow2}"
SYSROOT="${SYSROOT:-${HOME}/work/sysroot}"
SIFT_PREFIX="${SIFT_PREFIX:-${HOME}/work/install/sift-extractor}"
TOOL_DIR="${COLLAB_SRC}/tools/create_sift_dbow2_vocab"
# Export so the synthetic-image Python block sees overrides.
export IMAGES_DIR VOCAB_OUT

export PKG_CONFIG_PATH="${SYSROOT}/usr/lib/x86_64-linux-gnu/pkgconfig:${SYSROOT}/usr/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export LD_LIBRARY_PATH="${DBOW2_PREFIX}/lib:${SYSROOT}/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
export CMAKE_PREFIX_PATH="${SIFT_PREFIX}:${DBOW2_PREFIX}:${SYSROOT}/usr:${CMAKE_PREFIX_PATH:-}"

mkdir -p "$(dirname "${VOCAB_OUT}")" "${IMAGES_DIR}"

if [[ ! -d "${IMAGES_DIR}" ]] || [[ -z "$(find "${IMAGES_DIR}" -maxdepth 1 -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.pgm' \) | head -1)" ]]; then
  echo "No images in ${IMAGES_DIR}; synthesizing a small provisional set..."
  python3 - <<'PY'
import os, math
from pathlib import Path
try:
    import cv2
    import numpy as np
except ImportError as e:
    raise SystemExit(f"need OpenCV Python to synthesize images: {e}")
out = Path(os.environ.get("IMAGES_DIR", str(Path.home() / "work/datasets/vocab_images")))
out.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(0)
for i in range(40):
    img = np.zeros((480, 640), np.uint8)
    for _ in range(30):
        x, y = int(rng.integers(20, 620)), int(rng.integers(20, 460))
        cv2.circle(img, (x, y), int(rng.integers(3, 25)), int(rng.integers(80, 255)), -1)
    noise = rng.integers(0, 40, img.shape, dtype=np.uint8)
    img = cv2.add(img, noise)
    cv2.imwrite(str(out / f"synth_{i:03d}.png"), img)
print(f"wrote synthetic images under {out}")
PY
fi

echo "== compiling create_sift_dbow2_vocab =="
( cd "${TOOL_DIR}" && DBOW2_PREFIX="${DBOW2_PREFIX}" ./compile.sh )

echo "== training ${VOCAB_OUT} =="
"${TOOL_DIR}/build/create_sift_dbow2_vocab" \
  --images "${IMAGES_DIR}" \
  --out "${VOCAB_OUT}" \
  --k 10 --levels 3 --max-features 600 --max-images 60

ls -lh "${VOCAB_OUT}"

echo "== rebuild Collab SIFT (FSIFT bow_vocabulary) =="
# ROS setup scripts reference unset vars; disable nounset around them.
set +u
# shellcheck disable=SC1091
source /opt/ros/jazzy/setup.bash
set -u
export CMAKE_PREFIX_PATH="${SIFT_PREFIX}:${DBOW2_PREFIX}:${SYSROOT}/usr:${SYSROOT}/opt/ros/jazzy:${CMAKE_PREFIX_PATH:-}"
export LD_LIBRARY_PATH="${SIFT_PREFIX}/lib:${DBOW2_PREFIX}/lib:${SYSROOT}/usr/lib/x86_64-linux-gnu:${SYSROOT}/usr/lib:${SYSROOT}/opt/ros/jazzy/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
cd "${COLLAB_WS}"
# Match the known-good arc colcon flags (sysroot OpenCV + USE_PREBUILT_DEPS).
colcon build --base-paths "${COLLAB_SRC}/src" \
  --packages-select univloc_msgs univloc_slam univloc_tracker univloc_server \
  --cmake-args \
    -DUSE_SIFT_EXTRACTOR=ON \
    -DUSE_GPU_LEVEL_ZERO=OFF \
    -DUSE_PREBUILT_DEPS=ON \
    -DBUILD_TESTING=OFF \
    -DOpenCV_DIR="${SYSROOT}/usr/lib/x86_64-linux-gnu/cmake/opencv4" \
    -DCMAKE_LIBRARY_PATH="${SYSROOT}/usr/lib;${SYSROOT}/usr/lib/x86_64-linux-gnu" \
    -DCMAKE_INCLUDE_PATH="${SYSROOT}/usr/include" \
    -DOPENGL_INCLUDE_DIR="${SYSROOT}/usr/include" \
    -DOPENGL_opengl_LIBRARY="${SYSROOT}/usr/lib/x86_64-linux-gnu/libOpenGL.so" \
    -DOPENGL_glx_LIBRARY="${SYSROOT}/usr/lib/x86_64-linux-gnu/libGLX.so" \
    -DOPENGL_gl_LIBRARY="${SYSROOT}/usr/lib/x86_64-linux-gnu/libGL.so" \
    "-DCMAKE_EXE_LINKER_FLAGS=-L${SYSROOT}/usr/lib -L${SYSROOT}/usr/lib/x86_64-linux-gnu -Wl,-rpath-link,${SYSROOT}/usr/lib:${SYSROOT}/usr/lib/x86_64-linux-gnu -Wl,--allow-shlib-undefined -larmadillo -lminizip -lpq -lmysqlclient -lpcre2-16 -lodbc"

set +u
# shellcheck disable=SC1091
source "${COLLAB_WS}/install/setup.bash"
set -u
export AMENT_PREFIX_PATH="${SYSROOT}/usr:${AMENT_PREFIX_PATH:-}"
export LD_LIBRARY_PATH="${SIFT_PREFIX}/lib:${DBOW2_PREFIX}/lib:${SYSROOT}/usr/lib/x86_64-linux-gnu:${SYSROOT}/usr/lib:${SYSROOT}/opt/ros/jazzy/lib/x86_64-linux-gnu:${COLLAB_WS}/install/univloc_slam/lib:${LD_LIBRARY_PATH:-}"

echo "== smoke: server load vocab (timeout 20s) =="
set +e
timeout 20s ros2 run univloc_server univloc_server --ros-args \
  -p vocabulary:="${VOCAB_OUT}" \
  -p log_level:=info \
  -p rviz:=false 2>&1 | tee /tmp/sift_vocab_server_smoke.log
SERVER_RC=${PIPESTATUS[0]}
set -e

if grep -E -q "loading SIFT \(FSIFT\) vocabulary|wrong path to vocabulary|terminate|Segmentation" /tmp/sift_vocab_server_smoke.log; then
  grep -E "loading SIFT|wrong path|critical|Vocabulary|vocab" /tmp/sift_vocab_server_smoke.log || true
fi

if grep -q "wrong path to vocabulary" /tmp/sift_vocab_server_smoke.log; then
  echo "FAIL: vocab load rejected"
  exit 1
fi
if grep -qi "segmentation fault" /tmp/sift_vocab_server_smoke.log; then
  echo "FAIL: segfault during load"
  exit 1
fi
# timeout exit 124 is success for a running server that loaded vocab
if [[ ${SERVER_RC} -eq 124 ]] || grep -q "loading SIFT (FSIFT) vocabulary" /tmp/sift_vocab_server_smoke.log; then
  echo "PASS: server accepted ${VOCAB_OUT} (rc=${SERVER_RC})"
else
  echo "WARN: unexpected server rc=${SERVER_RC}; inspect /tmp/sift_vocab_server_smoke.log"
  exit 1
fi

echo "Done. Vocab: ${VOCAB_OUT}"
