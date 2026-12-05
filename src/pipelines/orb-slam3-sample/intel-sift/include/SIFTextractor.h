/**
* Intel SIFT front-end for ORB-SLAM3 using edge-ai-libraries sift_extractor.
* GPL-3.0-or-later applies via ORB-SLAM3; sift_extractor itself is Apache-2.0.
*/
#ifndef SIFTEXTRACTOR_H
#define SIFTEXTRACTOR_H

#include <memory>
#include <string>
#include <vector>

#include <opencv2/core/core.hpp>

namespace ORB_SLAM3
{

// Drop-in style extractor that produces float32 128-D SIFT descriptors and
// OpenCV keypoints with octave filled from sift_extractor.
class SIFTextractor
{
public:
    // nfeatures caps post-extraction; scaleFactor/nlevels seed sigma tables for
    // ORB-SLAM3 scale-aware geometry (SIFT octaves are mapped into this ladder).
    SIFTextractor(int nfeatures, float scaleFactor, int nlevels,
                  const std::string &backend = "opencl");

    ~SIFTextractor();

    // Same call signature as ORBextractor::operator(). Mask is applied via
    // sift_extractor::filter_features_by_mask when non-empty (CV_8U, 0=reject).
    int operator()(cv::InputArray image, cv::InputArray mask,
                   std::vector<cv::KeyPoint> &keypoints,
                   cv::OutputArray descriptors,
                   std::vector<int> &vLappingArea);

    int GetLevels() const { return nlevels_; }
    float GetScaleFactor() const { return scaleFactor_; }
    std::vector<float> GetScaleFactors() const { return mvScaleFactor_; }
    std::vector<float> GetInverseScaleFactors() const { return mvInvScaleFactor_; }
    std::vector<float> GetScaleSigmaSquares() const { return mvLevelSigma2_; }
    std::vector<float> GetInverseScaleSigmaSquares() const { return mvInvLevelSigma2_; }

private:
    void EnsureExtractor(int width, int height);
    void BuildScaleTables();

    int nfeatures_;
    float scaleFactor_;
    int nlevels_;
    std::string backend_name_;

    std::vector<float> mvScaleFactor_;
    std::vector<float> mvInvScaleFactor_;
    std::vector<float> mvLevelSigma2_;
    std::vector<float> mvInvLevelSigma2_;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace ORB_SLAM3

#endif
