/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Float SIFT descriptor helpers for DBoW2 (Collab USE_SIFT_FEATURES builds).
 * Companion to DBoW2::FORB; used by TemplatedVocabulary<FSIFT>.
 */

#ifndef OPENVSLAM_FEATURE_SIFT_FSIFT_H
#define OPENVSLAM_FEATURE_SIFT_FSIFT_H

#include <DBoW2/FClass.h>

#include <opencv2/core/core.hpp>
#include <string>
#include <vector>

namespace DBoW2
{

class FSIFT : protected FClass
{
public:
  typedef cv::Mat TDescriptor;  // CV_32F, 1x128
  typedef const TDescriptor * pDescriptor;
  static const int L;  // 128 floats

  static void meanValue(const std::vector<pDescriptor> & descriptors, TDescriptor & mean);
  /** Returns (1 - correlation) * 512 as int distance for vocabulary clustering. */
  static int distance(const TDescriptor & a, const TDescriptor & b);
  static std::string toString(const TDescriptor & a);
  static void fromString(TDescriptor & a, const std::string & s);
  static void toMat32F(const std::vector<TDescriptor> & descriptors, cv::Mat & mat);
};

}  // namespace DBoW2

#endif  // OPENVSLAM_FEATURE_SIFT_FSIFT_H
