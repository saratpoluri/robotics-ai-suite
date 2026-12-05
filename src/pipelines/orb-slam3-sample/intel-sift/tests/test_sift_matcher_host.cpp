/**
 * Host-only unit test for SIFTmatcher (no OpenCL / Arc required).
 * Build: g++ -std=c++17 test_sift_matcher_host.cpp ../src/SIFTmatcher.cc \
 *          -I../include `pkg-config --cflags --libs opencv4` -o test_sift_matcher_host
 */
#include "SIFTmatcher.h"

#include <cmath>
#include <iostream>
#include <opencv2/core.hpp>

static cv::Mat unit_row(float fill0, float fill1 = 0.0f)
{
  cv::Mat row(1, 128, CV_32F, cv::Scalar(0));
  row.at<float>(0, 0) = fill0;
  row.at<float>(0, 1) = fill1;
  const float n = static_cast<float>(cv::norm(row));
  if (n > 1e-6f)
    row /= n;
  return row;
}

int main()
{
  cv::Mat a, b;
  cv::vconcat(unit_row(1.0f), unit_row(0.0f, 1.0f), a);
  cv::vconcat(unit_row(1.0f), unit_row(0.0f, 1.0f), b);

  const float score = ORB_SLAM3::SIFTmatcher::DescriptorScore(a.row(0), b.row(0));
  if (score < 0.99f) {
    std::cerr << "expected near-1 correlation, got " << score << "\n";
    return 1;
  }

  const auto matches =
    ORB_SLAM3::SIFTmatcher::MatchBruteForce(a, b, 0.9f, true);
  if (matches.size() != 2) {
    std::cerr << "expected 2 mutual matches, got " << matches.size() << "\n";
    return 1;
  }

  std::cout << "test_sift_matcher_host ok\n";
  return 0;
}
