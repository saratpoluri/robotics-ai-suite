/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "feature/sift/sift_orb_compat.h"

#include <sift_extractor/extractor.hpp>
#include <sift_extractor/features.hpp>
#include <sift_extractor/match.hpp>
#include <sift_extractor/opencv_adapter.hpp>

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

struct orb_extractor::Impl
{
  std::unique_ptr<sift_extractor::Extractor> extractor;
  int width = 0;
  int height = 0;
};

orb_extractor::orb_extractor(
  const unsigned int max_num_keypts, const float scale_factor,
  const unsigned int num_levels, const unsigned int ini_fast_thr,
  const unsigned int min_fast_thr,
  const std::vector<std::vector<float>> & mask_rects)
: orb_params_(max_num_keypts, scale_factor, num_levels, ini_fast_thr, min_fast_thr),
  impl_(std::make_unique<Impl>())
{
  orb_params_.mask_rects_ = mask_rects;
  initialize();
}

orb_extractor::orb_extractor(const orb_params & params)
: orb_params_(params), impl_(std::make_unique<Impl>())
{
  initialize();
}

orb_extractor::~orb_extractor() = default;

void orb_extractor::initialize()
{
  calc_scale_factors();
  image_pyramid_.assign(orb_params_.num_levels_, cv::Mat{});
}

void orb_extractor::calc_scale_factors()
{
  scale_factors_ = orb_params::calc_scale_factors(
    orb_params_.num_levels_, orb_params_.scale_factor_);
  inv_scale_factors_ = orb_params::calc_inv_scale_factors(
    orb_params_.num_levels_, orb_params_.scale_factor_);
  level_sigma_sq_ = orb_params::calc_level_sigma_sq(
    orb_params_.num_levels_, orb_params_.scale_factor_);
  inv_level_sigma_sq_ = orb_params::calc_inv_level_sigma_sq(
    orb_params_.num_levels_, orb_params_.scale_factor_);
}

void orb_extractor::set_sift_backend(const std::string & backend)
{
  sift_backend_ = backend;
  impl_->extractor.reset();
  impl_->width = 0;
  impl_->height = 0;
}

void orb_extractor::ensure_extractor(int width, int height)
{
  if (impl_->extractor && impl_->width == width && impl_->height == height)
    return;

  sift_extractor::Backend backend = sift_extractor::Backend::Auto;
  if (sift_backend_ == "opencl")
    backend = sift_extractor::Backend::OpenCL;
  else if (sift_backend_ == "sycl")
    backend = sift_extractor::Backend::Sycl;
  else
    backend = sift_extractor::Backend::Auto;

  impl_->extractor =
    std::make_unique<sift_extractor::Extractor>(width, height, backend);
  impl_->width = width;
  impl_->height = height;
}

void orb_extractor::extract(
  const cv::_InputArray & in_image, const cv::_InputArray & in_image_mask,
  std::vector<cv::KeyPoint> & keypts, const cv::_OutputArray & out_descriptors)
{
  cv::Mat image = in_image.getMat();
  if (image.empty()) {
    keypts.clear();
    out_descriptors.release();
    return;
  }
  if (image.channels() == 3)
    cv::cvtColor(image, image, cv::COLOR_BGR2GRAY);
  else if (image.channels() == 4)
    cv::cvtColor(image, image, cv::COLOR_BGRA2GRAY);

  ensure_extractor(image.cols, image.rows);

  // Minimal single-level pyramid so stereo helpers have something to read.
  image_pyramid_[0] = image;
  for (unsigned int lvl = 1; lvl < orb_params_.num_levels_; ++lvl) {
    const float scale = scale_factors_[lvl];
    cv::resize(
      image, image_pyramid_[lvl], cv::Size(), 1.0 / scale, 1.0 / scale,
      cv::INTER_LINEAR);
  }

  auto features = sift_extractor::opencv::extract(*impl_->extractor, image);

  cv::Mat mask = in_image_mask.getMat();
  if (!mask.empty()) {
    if (mask.type() != CV_8UC1)
      throw std::invalid_argument("SIFT orb_compat mask must be CV_8UC1");
    if (!mask.isContinuous())
      mask = mask.clone();
    features = sift_extractor::filter_features_by_mask(
      features, mask.ptr<unsigned char>(), mask.cols, mask.rows);
  }

  sift_extractor::assign_octave_from_scale(features);

  if (orb_params_.max_num_keypts_ > 0 &&
    features.size() > orb_params_.max_num_keypts_)
  {
    std::partial_sort(
      features.begin(),
      features.begin() + static_cast<std::ptrdiff_t>(orb_params_.max_num_keypts_),
      features.end(),
      [](const sift_extractor::SiftFeature & a, const sift_extractor::SiftFeature & b) {
        return a.response > b.response;
      });
    features.resize(orb_params_.max_num_keypts_);
  }

  cv::Mat descriptors;
  sift_extractor::opencv::to_opencv(features, keypts, descriptors);
  for (auto & kp : keypts) {
    if (kp.octave < 0)
      kp.octave = 0;
    if (static_cast<unsigned int>(kp.octave) >= orb_params_.num_levels_)
      kp.octave = static_cast<int>(orb_params_.num_levels_ - 1);
  }
  descriptors.copyTo(out_descriptors);
}

unsigned int orb_extractor::get_max_num_keypoints() const
{
  return orb_params_.max_num_keypts_;
}

void orb_extractor::set_max_num_keypoints(const unsigned int max_num_keypts)
{
  orb_params_.max_num_keypts_ = max_num_keypts;
}

float orb_extractor::get_scale_factor() const { return orb_params_.scale_factor_; }

void orb_extractor::set_scale_factor(const float scale_factor)
{
  orb_params_.scale_factor_ = scale_factor;
  calc_scale_factors();
}

unsigned int orb_extractor::get_num_scale_levels() const
{
  return orb_params_.num_levels_;
}

void orb_extractor::set_num_scale_levels(const unsigned int num_levels)
{
  orb_params_.num_levels_ = num_levels;
  calc_scale_factors();
  image_pyramid_.assign(num_levels, cv::Mat{});
}

unsigned int orb_extractor::get_initial_fast_threshold() const
{
  return orb_params_.ini_fast_thr_;
}

void orb_extractor::set_initial_fast_threshold(const unsigned int v)
{
  orb_params_.ini_fast_thr_ = v;
}

unsigned int orb_extractor::get_minimum_fast_threshold() const
{
  return orb_params_.min_fast_thr;
}

void orb_extractor::set_minimum_fast_threshold(const unsigned int v)
{
  orb_params_.min_fast_thr = v;
}

std::vector<float> orb_extractor::get_scale_factors() const
{
  return scale_factors_;
}

std::vector<float> orb_extractor::get_inv_scale_factors() const
{
  return inv_scale_factors_;
}

std::vector<float> orb_extractor::get_level_sigma_sq() const
{
  return level_sigma_sq_;
}

std::vector<float> orb_extractor::get_inv_level_sigma_sq() const
{
  return inv_level_sigma_sq_;
}

void orb_extractor::get_image_pyramid(std::vector<cv::Mat> & image_pyramid)
{
  image_pyramid = image_pyramid_;
}
