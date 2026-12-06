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

# Keep extractor/matcher sources in sync with intel-sift/ (patch may be stale).
if [[ -f "${ROOT}/intel-sift/src/SIFTextractor.cc" ]]; then
  cp -v "${ROOT}/intel-sift/src/SIFTextractor.cc" "${ORB}/src/"
  cp -v "${ROOT}/intel-sift/src/SIFTmatcher.cc" "${ORB}/src/"
  cp -v "${ROOT}/intel-sift/include/SIFTextractor.h" "${ORB}/include/"
  cp -v "${ROOT}/intel-sift/include/SIFTmatcher.h" "${ORB}/include/"
fi

# Tracking ctor must stash the settings path for newParameterLoader (no strSettingPath there).
if [[ -f "${ORB}/include/Tracking.h" ]] && ! grep -q 'mstrSettingFile' "${ORB}/include/Tracking.h"; then
  sed -i '/std::string mSiftBackend = "opencl";/a\    std::string mstrSettingFile;' "${ORB}/include/Tracking.h"
  echo "Added Tracking::mstrSettingFile"
fi
if [[ -f "${ORB}/src/Tracking.cc" ]] && ! grep -q 'mstrSettingFile = strSettingPath' "${ORB}/src/Tracking.cc"; then
  sed -i '/Load camera parameters from settings file/i\    mstrSettingFile = strSettingPath;\n' "${ORB}/src/Tracking.cc"
  echo "Tracking ctor stores mstrSettingFile"
fi
if [[ -f "${ORB}/src/Tracking.cc" ]]; then
  sed -i 's/cv::FileStorage fsTmp(strSettingPath,/cv::FileStorage fsTmp(mstrSettingFile,/g' "${ORB}/src/Tracking.cc"
fi

# Upstream ORB_SLAM3 uses plain target_link_libraries; keep SIFT links plain.
if [[ -f "${ORB}/CMakeLists.txt" ]]; then
  sed -i 's/target_link_libraries(${PROJECT_NAME} PUBLIC sift_extractor::sift_extractor)/target_link_libraries(${PROJECT_NAME} sift_extractor::sift_extractor)/' "${ORB}/CMakeLists.txt"
  sed -i 's/target_link_libraries(${PROJECT_NAME} PUBLIC sift_extractor::sift_opencv_adapter)/target_link_libraries(${PROJECT_NAME} sift_extractor::sift_opencv_adapter)/' "${ORB}/CMakeLists.txt"
fi

# Pangolin (modern) needs C++14; ORB upstream defaults to C++11.
if [[ -f "${ORB}/CMakeLists.txt" ]] && grep -q -- '-std=c++11' "${ORB}/CMakeLists.txt"; then
  sed -i 's/-std=c++11/-std=c++14/g; s/-std=c++0x/-std=c++14/g' "${ORB}/CMakeLists.txt"
  echo "Raised ORB_SLAM3 compile flag to -std=c++14"
fi

echo
echo "Done. Configure with -DWITH_SIFT_EXTRACTOR=ON after installing libsift-extractor-dev."
echo "Yaml: Feature.type: SIFT  (see intel-sift/config/EuRoC_SIFT_example.yaml)"
echo "Vocab train (CPU OpenCV): intel-sift/scripts/train_sift_vocab.py"
