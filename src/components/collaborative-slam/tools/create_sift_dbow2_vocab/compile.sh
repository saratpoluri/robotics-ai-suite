#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Build create_sift_dbow2_vocab against a user-prefix or system DBoW2 + OpenCV.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
COLLAB_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
FSIFT_DIR="${COLLAB_ROOT}/src/univloc_slam/feature/sift"
OUT_DIR="${SCRIPT_DIR}/build"
mkdir -p "${OUT_DIR}"

DBOW2_PREFIX="${DBOW2_PREFIX:-${HOME}/work/install/dbow2}"
SYSROOT="${SYSROOT:-${HOME}/work/sysroot}"
# Prefer sysroot pkg-config when present (arc Collab layout).
if [[ -d "${SYSROOT}/usr/lib/x86_64-linux-gnu/pkgconfig" ]]; then
  export PKG_CONFIG_PATH="${SYSROOT}/usr/lib/x86_64-linux-gnu/pkgconfig:${PKG_CONFIG_PATH:-}"
fi
OPENCV_CFLAGS="$(pkg-config --cflags opencv4 2>/dev/null || pkg-config --cflags opencv || true)"
# Link only modules this trainer needs — full `pkg-config --libs opencv4` pulls
# GDAL/armadillo and breaks under the arc sysroot without extra linker flags.
OPENCV_LIBDIR=""
if [[ -d "${SYSROOT}/usr/lib/x86_64-linux-gnu" ]]; then
  OPENCV_LIBDIR="${SYSROOT}/usr/lib/x86_64-linux-gnu"
elif [[ -d /usr/lib/x86_64-linux-gnu ]]; then
  OPENCV_LIBDIR="/usr/lib/x86_64-linux-gnu"
fi
OPENCV_LIBS="-lopencv_features2d -lopencv_imgcodecs -lopencv_imgproc -lopencv_core"
if [[ -n "${OPENCV_LIBDIR}" ]]; then
  # imgcodecs NEEDED→gdal→armadillo; match Collab's sysroot link workarounds.
  OPENCV_LIBS="-L${OPENCV_LIBDIR} -L${SYSROOT}/usr/lib \
    -Wl,-rpath,${OPENCV_LIBDIR} \
    -Wl,-rpath-link,${OPENCV_LIBDIR}:${SYSROOT}/usr/lib \
    -Wl,--allow-shlib-undefined -larmadillo \
    ${OPENCV_LIBS}"
fi
# Sysroot .pc files often emit -I/usr/...; rewrite to the actual sysroot tree.
if [[ -d "${SYSROOT}/usr/include/opencv4" ]]; then
  OPENCV_CFLAGS="-I${SYSROOT}/usr/include/opencv4 ${OPENCV_CFLAGS}"
fi

# Debian/ROS package installs libdbow2.so; upstream builds may use libDBoW2.so.
DBOW2_LIB_FLAG="-lDBoW2"
if [[ -f "${DBOW2_PREFIX}/lib/libdbow2.so" ]] && [[ ! -f "${DBOW2_PREFIX}/lib/libDBoW2.so" ]]; then
  DBOW2_LIB_FLAG="-ldbow2"
fi

CXX="${CXX:-g++}"
echo "DBOW2_PREFIX=${DBOW2_PREFIX}"
echo "SYSROOT=${SYSROOT}"
echo "DBOW2_LIB_FLAG=${DBOW2_LIB_FLAG}"
echo "Building ${OUT_DIR}/create_sift_dbow2_vocab"

"${CXX}" -std=c++17 -O2 -Wall \
  -I"${COLLAB_ROOT}/src/univloc_slam" \
  -I"${DBOW2_PREFIX}/include" \
  ${OPENCV_CFLAGS} \
  "${SCRIPT_DIR}/create_sift_dbow2_vocab.cpp" \
  "${FSIFT_DIR}/FSIFT.cpp" \
  -o "${OUT_DIR}/create_sift_dbow2_vocab" \
  -L"${DBOW2_PREFIX}/lib" -Wl,-rpath,"${DBOW2_PREFIX}/lib" \
  ${DBOW2_LIB_FLAG} ${OPENCV_LIBS}

echo "OK: ${OUT_DIR}/create_sift_dbow2_vocab"
