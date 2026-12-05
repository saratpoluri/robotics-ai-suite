#!/usr/bin/env bash
# Copy Intel SIFT front-end sources into a checked-out ORB_SLAM3 tree and
# append CMake wiring. Run from orb-slam3-sample/:
#   ./intel-sift/apply_sift_frontend.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ORB="${ROOT}/ORB_SLAM3"
if [[ ! -f "${ORB}/CMakeLists.txt" ]]; then
  echo "ORB_SLAM3 missing. Clone or init the submodule first." >&2
  exit 1
fi

cp -v "${ROOT}/intel-sift/include/"*.h "${ORB}/include/"
cp -v "${ROOT}/intel-sift/src/"*.cc "${ORB}/src/"

MARKER="WITH_SIFT_EXTRACTOR Intel SIFT front-end"
if ! grep -q "${MARKER}" "${ORB}/CMakeLists.txt"; then
  cat >> "${ORB}/CMakeLists.txt" <<'EOF'

# --- WITH_SIFT_EXTRACTOR Intel SIFT front-end ---
option(WITH_SIFT_EXTRACTOR "Build Intel SIFT front-end (sift_extractor)" OFF)
if(WITH_SIFT_EXTRACTOR)
  find_package(sift_extractor REQUIRED)
  target_sources(${PROJECT_NAME} PRIVATE
    src/SIFTextractor.cc
    src/SIFTmatcher.cc
    include/SIFTextractor.h
    include/SIFTmatcher.h)
  target_link_libraries(${PROJECT_NAME} PUBLIC sift_extractor::sift_extractor)
  if(TARGET sift_extractor::sift_opencv_adapter)
    target_link_libraries(${PROJECT_NAME} PUBLIC sift_extractor::sift_opencv_adapter)
  endif()
  target_compile_definitions(${PROJECT_NAME} PUBLIC WITH_SIFT_EXTRACTOR=1)
  message(STATUS "Intel SIFT front-end enabled")
endif()
EOF
fi

echo "Applied. Configure ORB_SLAM3 with -DWITH_SIFT_EXTRACTOR=ON after installing libsift-extractor-dev."
