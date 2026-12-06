/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "feature/sift/FSIFT.h"

#include <cmath>
#include <sstream>

namespace DBoW2
{

const int FSIFT::L = 128;

void FSIFT::meanValue(const std::vector<FSIFT::pDescriptor> & descriptors, FSIFT::TDescriptor & mean)
{
  if (descriptors.empty()) {
    mean.release();
    return;
  }
  if (descriptors.size() == 1) {
    mean = descriptors[0]->clone();
    return;
  }

  mean = cv::Mat::zeros(1, FSIFT::L, CV_32F);
  for (size_t i = 0; i < descriptors.size(); ++i) {
    mean += *descriptors[i];
  }
  mean /= static_cast<float>(descriptors.size());
  const float norm = static_cast<float>(cv::norm(mean));
  if (norm > 1e-6f) {
    mean /= norm;
  }
}

int FSIFT::distance(const FSIFT::TDescriptor & a, const FSIFT::TDescriptor & b)
{
  const float * pa = a.ptr<float>(0);
  const float * pb = b.ptr<float>(0);
  float score = 0.0f;
  for (int i = 0; i < FSIFT::L; ++i) {
    score += pa[i] * pb[i];
  }
  const float dist = (1.0f - score) * 512.0f;
  if (dist <= 0.0f) {
    return 0;
  }
  if (dist >= 512.0f) {
    return 512;
  }
  return static_cast<int>(dist + 0.5f);
}

std::string FSIFT::toString(const FSIFT::TDescriptor & a)
{
  std::stringstream ss;
  const float * p = a.ptr<float>(0);
  for (int i = 0; i < FSIFT::L; ++i) {
    ss << p[i] << " ";
  }
  return ss.str();
}

void FSIFT::fromString(FSIFT::TDescriptor & a, const std::string & s)
{
  a.create(1, FSIFT::L, CV_32F);
  float * p = a.ptr<float>(0);
  std::stringstream ss(s);
  for (int i = 0; i < FSIFT::L; ++i) {
    ss >> p[i];
  }
}

void FSIFT::toMat32F(const std::vector<TDescriptor> & descriptors, cv::Mat & mat)
{
  if (descriptors.empty()) {
    mat.release();
    return;
  }
  const int N = static_cast<int>(descriptors.size());
  mat.create(N, FSIFT::L, CV_32F);
  for (int i = 0; i < N; ++i) {
    descriptors[static_cast<size_t>(i)].copyTo(mat.row(i));
  }
}

}  // namespace DBoW2
