#!/usr/bin/env bash
# Apply Intel SIFT front-end into a checked-out ORB_SLAM3 tree.
# Run from orb-slam3-sample/:
#   ./intel-sift/apply_sift_frontend.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ORB="${ROOT}/ORB_SLAM3"
PATCH="${ROOT}/intel-sift/patches/0006-intel-sift-frontend-wiring.patch"

if [[ ! -f "${ORB}/CMakeLists.txt" ]]; then
  echo "ORB_SLAM3 missing. Clone or init the submodule first." >&2
  exit 1
fi

# Prefer the cumulative wiring patch when present (idempotent-ish: skip if marker exists).
if [[ -f "${PATCH}" ]]; then
  if grep -q "WITH_SIFT_EXTRACTOR Intel SIFT front-end" "${ORB}/CMakeLists.txt" 2>/dev/null; then
    echo "SIFT front-end already present in ORB_SLAM3 (CMake marker found)."
  else
    echo "Applying ${PATCH}"
    git -C "${ORB}" apply --whitespace=nowarn "${PATCH}" || {
      echo "git apply failed; falling back to file copy" >&2
      cp -v "${ROOT}/intel-sift/include/"*.h "${ORB}/include/"
      cp -v "${ROOT}/intel-sift/src/"*.cc "${ORB}/src/"
    }
  fi
else
  cp -v "${ROOT}/intel-sift/include/"*.h "${ORB}/include/"
  cp -v "${ROOT}/intel-sift/src/"*.cc "${ORB}/src/"
fi

# FSIFT vocabulary helpers (optional; for provisional BoW work)
mkdir -p "${ORB}/Thirdparty/DBoW2/DBoW2"
if [[ -f "${ROOT}/intel-sift/Thirdparty/DBoW2/DBoW2/FSIFT.h" ]]; then
  cp -v "${ROOT}/intel-sift/Thirdparty/DBoW2/DBoW2/FSIFT.h" "${ORB}/Thirdparty/DBoW2/DBoW2/"
  cp -v "${ROOT}/intel-sift/Thirdparty/DBoW2/DBoW2/FSIFT.cpp" "${ORB}/Thirdparty/DBoW2/DBoW2/"
fi
if [[ -f "${ROOT}/intel-sift/include/SIFTVocabulary.h" ]]; then
  cp -v "${ROOT}/intel-sift/include/SIFTVocabulary.h" "${ORB}/include/"
fi

# Ensure DBoW2 builds FSIFT when sources are present
DBOW_CMAKE="${ORB}/Thirdparty/DBoW2/CMakeLists.txt"
if [[ -f "${DBOW_CMAKE}" ]] && ! grep -q 'FSIFT' "${DBOW_CMAKE}"; then
  sed -i '/DBoW2\/FORB.h/a\  DBoW2/FSIFT.h' "${DBOW_CMAKE}"
  sed -i '/DBoW2\/FORB.cpp/a\  DBoW2/FSIFT.cpp' "${DBOW_CMAKE}"
  echo "Patched DBoW2 CMakeLists.txt for FSIFT"
fi

echo
echo "Done. Configure with -DWITH_SIFT_EXTRACTOR=ON after installing libsift-extractor-dev."
echo "Yaml: Feature.type: SIFT  (see intel-sift/config/EuRoC_SIFT_example.yaml)"
echo "Vocab train (CPU OpenCV): intel-sift/scripts/train_sift_vocab.py"
