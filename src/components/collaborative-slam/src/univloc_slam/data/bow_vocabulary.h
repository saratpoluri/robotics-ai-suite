/*
 * Copyright (C) 2025 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef OPENVSLAM_DATA_BOW_VOCABULARY_H
#define OPENVSLAM_DATA_BOW_VOCABULARY_H

#ifdef USE_DBOW2
#include <DBoW2/TemplatedVocabulary.h>
#ifdef USE_SIFT_FEATURES
#include "feature/sift/FSIFT.h"
#else
#include <DBoW2/FORB.h>
#endif  // USE_SIFT_FEATURES
#else
#include <fbow/fbow.h>
#endif  // USE_DBOW2

namespace openvslam
{
namespace data
{

#ifdef USE_DBOW2

#ifdef USE_SIFT_FEATURES
//! Float128 SIFT DBoW2 vocabulary (load a .dbow2 trained with FSIFT)
typedef DBoW2::TemplatedVocabulary<DBoW2::FSIFT::TDescriptor, DBoW2::FSIFT> bow_vocabulary;
#else
typedef DBoW2::TemplatedVocabulary<DBoW2::FORB::TDescriptor, DBoW2::FORB> bow_vocabulary;
#endif  // USE_SIFT_FEATURES

#else

typedef fbow::Vocabulary bow_vocabulary;

#endif  // USE_DBOW2

}  // namespace data
}  // namespace openvslam

#endif  // OPENVSLAM_DATA_BOW_VOCABULARY_H
