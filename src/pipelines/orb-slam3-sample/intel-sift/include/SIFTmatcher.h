/**
* Float SIFT descriptor helpers for ORB-SLAM3 (L2 / correlation + Lowe ratio).
* Use when Frame/KeyFrame descriptors are CV_32F 128-D instead of ORB CV_8U 32.
*/
#ifndef SIFTMATCHER_H
#define SIFTMATCHER_H

#include <opencv2/core/core.hpp>
#include <utility>
#include <vector>

namespace ORB_SLAM3
{

class SIFTmatcher
{
public:
    // Dot-product score for L2-normalized SIFT rows (higher is better).
    static float DescriptorScore(const cv::Mat &a, const cv::Mat &b);

    // Lowe ratio on correlation scores: accept if second/best < nnratio.
    // Returns (query_idx, train_idx) pairs.
    static std::vector<std::pair<int, int>>
    MatchBruteForce(const cv::Mat &descriptors1, const cv::Mat &descriptors2,
                    float nnratio = 0.8f, bool mutual = true);
};

} // namespace ORB_SLAM3

#endif
