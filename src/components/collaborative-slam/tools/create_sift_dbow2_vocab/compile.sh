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
OPENCV_CFLAGS="$(pkg-config --cflags opencv4 2>/dev/null || pkg-config --cflags opencv)"
OPENCV_LIBS="$(pkg-config --libs opencv4 2>/dev/null || pkg-config --libs opencv)"

CXX="${CXX:-g++}"
echo "DBOW2_PREFIX=${DBOW2_PREFIX}"
echo "Building ${OUT_DIR}/create_sift_dbow2_vocab"

"${CXX}" -std=c++17 -O2 -Wall \
  -I"${COLLAB_ROOT}/src/univloc_slam" \
  -I"${DBOW2_PREFIX}/include" \
  ${OPENCV_CFLAGS} \
  "${SCRIPT_DIR}/create_sift_dbow2_vocab.cpp" \
  "${FSIFT_DIR}/FSIFT.cpp" \
  -o "${OUT_DIR}/create_sift_dbow2_vocab" \
  -L"${DBOW2_PREFIX}/lib" -Wl,-rpath,"${DBOW2_PREFIX}/lib" \
  -lDBoW2 ${OPENCV_LIBS}

echo "OK: ${OUT_DIR}/create_sift_dbow2_vocab"
