/**
* SIFT DBoW2 vocabulary typedef for ORB-SLAM3 SIFT mode.
*/
#ifndef SIFTVOCABULARY_H
#define SIFTVOCABULARY_H

#include "Thirdparty/DBoW2/DBoW2/FSIFT.h"
#include "Thirdparty/DBoW2/DBoW2/TemplatedVocabulary.h"

namespace ORB_SLAM3
{

typedef DBoW2::TemplatedVocabulary<DBoW2::FSIFT::TDescriptor, DBoW2::FSIFT>
  SIFTVocabulary;

} // namespace ORB_SLAM3

#endif
