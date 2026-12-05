/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Helpers to pack/unpack ORB vs SIFT descriptors for univloc_msgs.
 */

#ifndef UNIVLOC_DESCRIPTOR_CODEC_H
#define UNIVLOC_DESCRIPTOR_CODEC_H

#include <opencv2/core.hpp>

#include <cstring>
#include <type_traits>
#include <vector>

namespace openvslam
{
namespace data
{

enum class FeatureType : uint8_t
{
  ORB = 0,
  SIFT = 1
};

#ifdef USE_SIFT_FEATURES
inline FeatureType local_feature_type() { return FeatureType::SIFT; }
#else
inline FeatureType local_feature_type() { return FeatureType::ORB; }
#endif

inline cv::Mat sift_descriptors_from_float_rows(const cv::Mat & descriptors)
{
  CV_Assert(descriptors.type() == CV_32F);
  CV_Assert(descriptors.cols == 128);
  return descriptors.clone();
}

template<typename SiftDescMsg>
inline void fill_sift_desc_msg(SiftDescMsg & msg, const cv::Mat & row)
{
  CV_Assert(row.type() == CV_32F && row.cols == 128 && row.rows == 1);
  const float * src = row.ptr<float>(0);
  for (int i = 0; i < 128; ++i) {
    msg.m_descriptor[static_cast<size_t>(i)] = src[i];
  }
}

template<typename SiftDescMsg>
inline cv::Mat sift_mat_from_msgs(const std::vector<SiftDescMsg> & msgs)
{
  cv::Mat out(static_cast<int>(msgs.size()), 128, CV_32F);
  for (size_t i = 0; i < msgs.size(); ++i) {
    float * dst = out.ptr<float>(static_cast<int>(i));
    for (int j = 0; j < 128; ++j) {
      dst[j] = msgs[i].m_descriptor[static_cast<size_t>(j)];
    }
  }
  return out;
}

/** One landmark descriptor from Landmark/Mappoint msg fields (ORB or SIFT). */
template<typename LandmarkMsg>
inline cv::Mat landmark_descriptor_from_msg(const LandmarkMsg & msg)
{
#ifdef USE_SIFT_FEATURES
  if (msg.feature_type == static_cast<uint8_t>(FeatureType::SIFT)) {
    if (msg.mv_sift_descriptors.empty()) {
      return cv::Mat();
    }
    return sift_mat_from_msgs(msg.mv_sift_descriptors).row(0).clone();
  }
  return cv::Mat();
#else
  if (msg.mv_descriptors.empty()) {
    return cv::Mat();
  }
  return cv::Mat(
           1, static_cast<int>(msg.mv_descriptors[0].m_descriptor.size()), CV_8UC1,
           const_cast<uint8_t *>(msg.mv_descriptors[0].m_descriptor.data()))
    .clone();
#endif
}

template<typename LandmarkMsg>
inline void fill_landmark_descriptor_msg(LandmarkMsg & msg, const cv::Mat & descriptor)
{
#ifdef USE_SIFT_FEATURES
  msg.feature_type = static_cast<uint8_t>(FeatureType::SIFT);
  msg.mv_descriptors.clear();
  msg.mv_sift_descriptors.clear();
  if (descriptor.empty() || descriptor.type() != CV_32F || descriptor.cols != 128) {
    return;
  }
  using SiftDescMsg = typename std::decay<decltype(msg.mv_sift_descriptors[0])>::type;
  SiftDescMsg sift_msg;
  const cv::Mat row =
    (descriptor.rows == 1) ? descriptor : descriptor.reshape(1, 1);
  fill_sift_desc_msg(sift_msg, row);
  msg.mv_sift_descriptors.push_back(sift_msg);
#else
  msg.feature_type = static_cast<uint8_t>(FeatureType::ORB);
  msg.mv_sift_descriptors.clear();
  msg.mv_descriptors.resize(1);
  if (descriptor.empty() || descriptor.cols != static_cast<int>(msg.mv_descriptors[0].m_descriptor.size())) {
    msg.mv_descriptors.clear();
    return;
  }
  std::memcpy(
    msg.mv_descriptors[0].m_descriptor.data(), descriptor.ptr(0),
    static_cast<size_t>(descriptor.cols));
#endif
}

}  // namespace data
}  // namespace openvslam

#endif
