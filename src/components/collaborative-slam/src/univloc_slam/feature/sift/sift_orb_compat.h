/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Compile-time SIFT stand-in for class orb_extractor (same pattern as
 * liborb-lze). Built only when USE_SIFT_FEATURES is defined. Wraps
 * edge-ai-libraries sift_extractor; descriptors are CV_32F 128-D.
 */

#ifndef OPENVSLAM_FEATURE_SIFT_ORB_COMPAT_H
#define OPENVSLAM_FEATURE_SIFT_ORB_COMPAT_H

#include "feature/orb_params.h"

#include <memory>
#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>
#include <string>
#include <vector>

class orb_extractor
{
public:
  orb_extractor() = delete;

  orb_extractor(
    const unsigned int max_num_keypts, const float scale_factor,
    const unsigned int num_levels, const unsigned int ini_fast_thr,
    const unsigned int min_fast_thr,
    const std::vector<std::vector<float>> & mask_rects = {});

  explicit orb_extractor(const orb_params & orb_params);

  virtual ~orb_extractor();

  void extract(
    const cv::_InputArray & in_image, const cv::_InputArray & in_image_mask,
    std::vector<cv::KeyPoint> & keypts, const cv::_OutputArray & out_descriptors);

  unsigned int get_max_num_keypoints() const;
  void set_max_num_keypoints(const unsigned int max_num_keypts);

  float get_scale_factor() const;
  void set_scale_factor(const float scale_factor);

  unsigned int get_num_scale_levels() const;
  void set_num_scale_levels(const unsigned int num_levels);

  unsigned int get_initial_fast_threshold() const;
  void set_initial_fast_threshold(const unsigned int initial_fast_threshold);

  unsigned int get_minimum_fast_threshold() const;
  void set_minimum_fast_threshold(const unsigned int minimum_fast_threshold);

  std::vector<float> get_scale_factors() const;
  std::vector<float> get_inv_scale_factors() const;
  std::vector<float> get_level_sigma_sq() const;
  std::vector<float> get_inv_level_sigma_sq() const;

  void get_image_pyramid(std::vector<cv::Mat> & image_pyramid);

  // SIFT-specific: "opencl" | "sycl" | "auto"
  void set_sift_backend(const std::string & backend);

private:
  void initialize();
  void calc_scale_factors();
  void ensure_extractor(int width, int height);

  orb_params orb_params_;
  std::vector<float> scale_factors_;
  std::vector<float> inv_scale_factors_;
  std::vector<float> level_sigma_sq_;
  std::vector<float> inv_level_sigma_sq_;
  std::vector<cv::Mat> image_pyramid_;
  std::string sift_backend_ = "opencl";

  struct Impl;
  std::unique_ptr<Impl> impl_;
};

#endif
