/**
* Float SIFT descriptor helpers for ORB-SLAM3.
*/
#include "SIFTmatcher.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ORB_SLAM3
{

float SIFTmatcher::DescriptorScore(const cv::Mat &a, const cv::Mat &b)
{
    CV_Assert(a.type() == CV_32F && b.type() == CV_32F);
    CV_Assert(a.cols == 128 && b.cols == 128);
    const float *pa = a.ptr<float>(0);
    const float *pb = b.ptr<float>(0);
    float score = 0.0f;
    for (int i = 0; i < 128; ++i)
        score += pa[i] * pb[i];
    return score;
}

std::vector<std::pair<int, int>>
SIFTmatcher::MatchBruteForce(const cv::Mat &descriptors1,
                             const cv::Mat &descriptors2, float nnratio,
                             bool mutual)
{
    CV_Assert(descriptors1.type() == CV_32F && descriptors2.type() == CV_32F);
    const int n1 = descriptors1.rows;
    const int n2 = descriptors2.rows;
    std::vector<int> matches12(static_cast<std::size_t>(n1), -1);
    std::vector<float> ambiguity12(static_cast<std::size_t>(n1), 1.0f);

    for (int i = 0; i < n1; ++i)
    {
        float best = -1.0f;
        float second = -1.0f;
        int best_j = -1;
        const float *row = descriptors1.ptr<float>(i);
        for (int j = 0; j < n2; ++j)
        {
            const float *other = descriptors2.ptr<float>(j);
            float score = 0.0f;
            for (int d = 0; d < 128; ++d)
                score += row[d] * other[d];
            if (score > best)
            {
                second = best;
                best = score;
                best_j = j;
            }
            else if (score > second)
            {
                second = score;
            }
        }
        const float amb = second / (best + 1.0e-6f);
        if (best_j >= 0 && amb < nnratio)
        {
            matches12[static_cast<std::size_t>(i)] = best_j;
            ambiguity12[static_cast<std::size_t>(i)] = amb;
        }
    }

    if (!mutual)
    {
        std::vector<std::pair<int, int>> out;
        for (int i = 0; i < n1; ++i)
            if (matches12[static_cast<std::size_t>(i)] >= 0)
                out.emplace_back(i, matches12[static_cast<std::size_t>(i)]);
        return out;
    }

    std::vector<int> matches21(static_cast<std::size_t>(n2), -1);
    for (int j = 0; j < n2; ++j)
    {
        float best = -1.0f;
        float second = -1.0f;
        int best_i = -1;
        const float *row = descriptors2.ptr<float>(j);
        for (int i = 0; i < n1; ++i)
        {
            const float *other = descriptors1.ptr<float>(i);
            float score = 0.0f;
            for (int d = 0; d < 128; ++d)
                score += row[d] * other[d];
            if (score > best)
            {
                second = best;
                best = score;
                best_i = i;
            }
            else if (score > second)
            {
                second = score;
            }
        }
        if (best_i >= 0 && (second / (best + 1.0e-6f)) < nnratio)
            matches21[static_cast<std::size_t>(j)] = best_i;
    }

    std::vector<std::pair<int, int>> out;
    for (int i = 0; i < n1; ++i)
    {
        const int j = matches12[static_cast<std::size_t>(i)];
        if (j < 0)
            continue;
        if (matches21[static_cast<std::size_t>(j)] == i)
            out.emplace_back(i, j);
    }
    return out;
}

} // namespace ORB_SLAM3
