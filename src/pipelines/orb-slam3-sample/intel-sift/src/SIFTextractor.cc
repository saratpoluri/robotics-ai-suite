/**
* Intel SIFT front-end for ORB-SLAM3 using edge-ai-libraries sift_extractor.
*/
#include "SIFTextractor.h"

#include <sift_extractor/extractor.hpp>
#include <sift_extractor/features.hpp>
#include <sift_extractor/match.hpp>
#include <sift_extractor/opencv_adapter.hpp>

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace ORB_SLAM3
{

struct SIFTextractor::Impl
{
    std::unique_ptr<sift_extractor::Extractor> extractor;
    int width = 0;
    int height = 0;
};

SIFTextractor::SIFTextractor(int nfeatures, float scaleFactor, int nlevels,
                             const std::string &backend)
    : nfeatures_(nfeatures),
      scaleFactor_(scaleFactor),
      nlevels_(nlevels),
      backend_name_(backend),
      impl_(std::make_unique<Impl>())
{
    BuildScaleTables();
}

SIFTextractor::~SIFTextractor() = default;

void SIFTextractor::BuildScaleTables()
{
    mvScaleFactor_.resize(static_cast<std::size_t>(nlevels_));
    mvInvScaleFactor_.resize(static_cast<std::size_t>(nlevels_));
    mvLevelSigma2_.resize(static_cast<std::size_t>(nlevels_));
    mvInvLevelSigma2_.resize(static_cast<std::size_t>(nlevels_));
    mvScaleFactor_[0] = 1.0f;
    mvLevelSigma2_[0] = 1.0f;
    for (int i = 1; i < nlevels_; ++i)
    {
        mvScaleFactor_[static_cast<std::size_t>(i)] =
            mvScaleFactor_[static_cast<std::size_t>(i - 1)] * scaleFactor_;
        mvLevelSigma2_[static_cast<std::size_t>(i)] =
            mvScaleFactor_[static_cast<std::size_t>(i)] *
            mvScaleFactor_[static_cast<std::size_t>(i)];
    }
    for (int i = 0; i < nlevels_; ++i)
    {
        mvInvScaleFactor_[static_cast<std::size_t>(i)] =
            1.0f / mvScaleFactor_[static_cast<std::size_t>(i)];
        mvInvLevelSigma2_[static_cast<std::size_t>(i)] =
            1.0f / mvLevelSigma2_[static_cast<std::size_t>(i)];
    }
}

void SIFTextractor::EnsureExtractor(int width, int height)
{
    if (impl_->extractor && impl_->width == width && impl_->height == height)
        return;

    sift_extractor::Backend backend = sift_extractor::Backend::Auto;
    if (backend_name_ == "opencl")
        backend = sift_extractor::Backend::OpenCL;
    else if (backend_name_ == "sycl")
        backend = sift_extractor::Backend::Sycl;
    else if (backend_name_ == "auto")
        backend = sift_extractor::Backend::Auto;
    else
        throw std::invalid_argument("SIFTextractor: unknown backend " + backend_name_);

    impl_->extractor =
        std::make_unique<sift_extractor::Extractor>(width, height, backend);
    impl_->width = width;
    impl_->height = height;
}

int SIFTextractor::operator()(cv::InputArray _image, cv::InputArray _mask,
                              std::vector<cv::KeyPoint> &keypoints,
                              cv::OutputArray _descriptors,
                              std::vector<int> & /*vLappingArea*/)
{
    cv::Mat image = _image.getMat();
    if (image.empty())
        return 0;
    if (image.channels() == 3)
        cv::cvtColor(image, image, cv::COLOR_BGR2GRAY);
    else if (image.channels() == 4)
        cv::cvtColor(image, image, cv::COLOR_BGRA2GRAY);

    EnsureExtractor(image.cols, image.rows);

    auto features = sift_extractor::opencv::extract(*impl_->extractor, image);

    cv::Mat mask = _mask.getMat();
    if (!mask.empty())
    {
        if (mask.type() != CV_8UC1 || mask.cols != image.cols || mask.rows != image.rows)
            throw std::invalid_argument("SIFTextractor: mask must be CV_8UC1 image-sized");
        if (!mask.isContinuous())
            mask = mask.clone();
        features = sift_extractor::filter_features_by_mask(
            features, mask.ptr<unsigned char>(), mask.cols, mask.rows);
    }

    sift_extractor::assign_octave_from_scale(features);

    // Cap by response if over budget (functional default; retune on target HW).
    if (nfeatures_ > 0 &&
        static_cast<int>(features.size()) > nfeatures_)
    {
        std::partial_sort(features.begin(),
                          features.begin() + nfeatures_, features.end(),
                          [](const sift_extractor::SiftFeature &a,
                             const sift_extractor::SiftFeature &b) {
                              return a.response > b.response;
                          });
        features.resize(static_cast<std::size_t>(nfeatures_));
    }

    cv::Mat descriptors;
    sift_extractor::opencv::to_opencv(features, keypoints, descriptors);

    // Clamp octave into the configured ladder for ORB-SLAM3 geometry helpers.
    for (auto &kp : keypoints)
    {
        if (kp.octave < 0)
            kp.octave = 0;
        if (kp.octave >= nlevels_)
            kp.octave = nlevels_ - 1;
    }

    if (_descriptors.needed())
        descriptors.copyTo(_descriptors);
    return static_cast<int>(keypoints.size());
}

} // namespace ORB_SLAM3
