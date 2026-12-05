/*
 * Copyright (C) 2025 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef OPENVSLAM_MATCH_BASE_H
#define OPENVSLAM_MATCH_BASE_H

#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <opencv2/core.hpp>

namespace openvslam
{
namespace match
{

static constexpr unsigned int HAMMING_DIST_THR_LOW = 50;
static constexpr unsigned int HAMMING_DIST_THR_HIGH = 100;
static constexpr unsigned int MAX_HAMMING_DIST = 256;

#ifdef USE_SIFT_FEATURES
// Functional default: map (1 - correlation) into an ORB-like 0..256 distance so
// existing matcher thresholds continue to compile. Retune on target HW (Phase 5).
inline unsigned int compute_descriptor_distance_32(const cv::Mat & desc_1, const cv::Mat & desc_2)
{
  CV_Assert(desc_1.type() == CV_32F && desc_2.type() == CV_32F);
  CV_Assert(desc_1.cols >= 128 && desc_2.cols >= 128);
  const float * pa = desc_1.ptr<float>(0);
  const float * pb = desc_2.ptr<float>(0);
  float score = 0.0f;
  for (int i = 0; i < 128; ++i) {
    score += pa[i] * pb[i];
  }
  const float dist = (1.0f - score) * 128.0f;
  if (dist <= 0.0f) {
    return 0;
  }
  if (dist >= 255.0f) {
    return 255;
  }
  return static_cast<unsigned int>(dist + 0.5f);
}
#else
inline unsigned int compute_descriptor_distance_32(const cv::Mat & desc_1, const cv::Mat & desc_2)
{
  // http://graphics.stanford.edu/~seander/bithacks.html#CountBitsSetParallel

  constexpr uint32_t mask_1 = 0x55555555U;
  constexpr uint32_t mask_2 = 0x33333333U;
  constexpr uint32_t mask_3 = 0x0F0F0F0FU;
  constexpr uint32_t mask_4 = 0x01010101U;

  const auto * pa = desc_1.ptr<uint32_t>();
  const auto * pb = desc_2.ptr<uint32_t>();
  if (!pa) {
    // a bug, wait to be fixed!
    std::cout << "invalid pa descriptor!" << std::endl;
    abort();
  }
  if (!pb) {
    std::cout << "invalid pb descriptor!" << std::endl;
    abort();
  }

  unsigned int dist = 0;

  for (unsigned int i = 0; i < 8; ++i, ++pa, ++pb) {
    auto v = *pa ^ *pb;
    v -= ((v >> 1) & mask_1);
    v = (v & mask_2) + ((v >> 2) & mask_2);
    dist += (((v + (v >> 4)) & mask_3) * mask_4) >> 24;
  }

  return dist;
}
#endif

inline unsigned int compute_descriptor_distance_64(const cv::Mat & desc_1, const cv::Mat & desc_2)
{
  // https://stackoverflow.com/questions/21826292/t-sql-hamming-distance-function-capable-of-decimal-string-uint64?lq=1

  constexpr uint64_t mask_1 = 0x5555555555555555UL;
  constexpr uint64_t mask_2 = 0x3333333333333333UL;
  constexpr uint64_t mask_3 = 0x0F0F0F0F0F0F0F0FUL;
  constexpr uint64_t mask_4 = 0x0101010101010101UL;

  const auto * pa = desc_1.ptr<uint64_t>();
  const auto * pb = desc_2.ptr<uint64_t>();

  unsigned int dist = 0;

  for (unsigned int i = 0; i < 4; ++i, ++pa, ++pb) {
    auto v = *pa ^ *pb;
    v -= (v >> 1) & mask_1;
    v = (v & mask_2) + ((v >> 2) & mask_2);
    dist += (((v + (v >> 4)) & mask_3) * mask_4) >> 56;
  }

  return dist;
}

class base
{
public:
  base(const float lowe_ratio, const bool check_orientation)
  : lowe_ratio_(lowe_ratio), check_orientation_(check_orientation)
  {
  }

  virtual ~base() = default;

protected:
  const float lowe_ratio_;
  const bool check_orientation_;
};

}  // namespace match
}  // namespace openvslam

#endif  // OPENVSLAM_MATCH_BASE_H
