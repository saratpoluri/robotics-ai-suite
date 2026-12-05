/**
 * Float SIFT descriptor helpers for DBoW2 (provisional vocabulary training).
 * Companion to FORB; used when Feature.type is SIFT.
 */
#ifndef __D_T_F_SIFT__
#define __D_T_F_SIFT__

#include <opencv2/core/core.hpp>
#include <string>
#include <vector>

#include "FClass.h"

namespace DBoW2 {

class FSIFT: protected FClass
{
public:
  typedef cv::Mat TDescriptor; // CV_32F, 1x128
  typedef const TDescriptor *pDescriptor;
  static const int L; // 128 floats

  static void meanValue(const std::vector<pDescriptor> &descriptors,
                        TDescriptor &mean);
  // Returns (1 - correlation) * 512 as int distance for vocabulary clustering.
  static int distance(const TDescriptor &a, const TDescriptor &b);
  static std::string toString(const TDescriptor &a);
  static void fromString(TDescriptor &a, const std::string &s);
  static void toMat32F(const std::vector<TDescriptor> &descriptors, cv::Mat &mat);
};

} // namespace DBoW2

#endif
