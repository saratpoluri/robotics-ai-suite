/*
 * Copyright (C) 2026 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Train a provisional float-SIFT DBoW2 vocabulary (TemplatedVocabulary + FSIFT)
 * and write a binary .dbow2 loadable by Collaborative SLAM USE_SIFT_EXTRACTOR
 * builds after bow_vocabulary.h switches to FSIFT.
 *
 * Build (on arc, against user-prefix DBoW2):
 *   ./compile.sh
 *
 * Usage:
 *   ./create_sift_dbow2_vocab --images /path/to/images --out ~/work/vocab/sift_vocab.dbow2 \
 *       --k 10 --levels 3 --max-features 800 --max-images 80
 */

#include "feature/sift/FSIFT.h"

#include <DBoW2/TemplatedVocabulary.h>

#include <opencv2/features2d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

using SiftVocab = DBoW2::TemplatedVocabulary<DBoW2::FSIFT::TDescriptor, DBoW2::FSIFT>;

namespace
{

bool is_image(const fs::path & p)
{
  std::string ext = p.extension().string();
  std::transform(ext.begin(), ext.end(), ext.begin(),
    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".pgm" || ext == ".bmp";
}

void l2_normalize_row(cv::Mat & row)
{
  const float n = static_cast<float>(cv::norm(row));
  if (n > 1e-6f) {
    row /= n;
  }
}

struct Options
{
  std::string images_dir;
  std::string out_path = "sift_vocab.dbow2";
  int k = 10;
  int levels = 3;
  int max_features = 800;
  int max_images = 80;
};

void usage(const char * argv0)
{
  std::cerr
    << "Usage: " << argv0
    << " --images DIR [--out FILE] [--k N] [--levels N] [--max-features N] [--max-images N]\n";
}

bool parse_args(int argc, char ** argv, Options & opt)
{
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    auto need = [&](const char * name) -> std::string {
      if (i + 1 >= argc) {
        throw std::runtime_error(std::string("missing value for ") + name);
      }
      return argv[++i];
    };
    if (a == "--images") {
      opt.images_dir = need("--images");
    } else if (a == "--out") {
      opt.out_path = need("--out");
    } else if (a == "--k") {
      opt.k = std::stoi(need("--k"));
    } else if (a == "--levels") {
      opt.levels = std::stoi(need("--levels"));
    } else if (a == "--max-features") {
      opt.max_features = std::stoi(need("--max-features"));
    } else if (a == "--max-images") {
      opt.max_images = std::stoi(need("--max-images"));
    } else if (a == "-h" || a == "--help") {
      usage(argv[0]);
      return false;
    } else {
      throw std::runtime_error("unknown arg: " + a);
    }
  }
  if (opt.images_dir.empty()) {
    usage(argv[0]);
    return false;
  }
  return true;
}

}  // namespace

int main(int argc, char ** argv)
{
  Options opt;
  try {
    if (!parse_args(argc, argv, opt)) {
      return 2;
    }
  } catch (const std::exception & e) {
    std::cerr << e.what() << "\n";
    usage(argv[0]);
    return 2;
  }

  std::vector<fs::path> images;
  for (const auto & entry : fs::directory_iterator(opt.images_dir)) {
    if (entry.is_regular_file() && is_image(entry.path())) {
      images.push_back(entry.path());
    }
  }
  std::sort(images.begin(), images.end());
  if (static_cast<int>(images.size()) > opt.max_images) {
    images.resize(static_cast<size_t>(opt.max_images));
  }
  if (images.empty()) {
    std::cerr << "no images under " << opt.images_dir << "\n";
    return 1;
  }

  cv::Ptr<cv::SIFT> sift = cv::SIFT::create(opt.max_features);
  std::vector<std::vector<cv::Mat>> training_features;
  training_features.reserve(images.size());

  for (const auto & path : images) {
    cv::Mat img = cv::imread(path.string(), cv::IMREAD_GRAYSCALE);
    if (img.empty()) {
      std::cerr << "skip unreadable: " << path << "\n";
      continue;
    }
    std::vector<cv::KeyPoint> kps;
    cv::Mat desc;
    sift->detectAndCompute(img, cv::noArray(), kps, desc);
    if (desc.empty()) {
      std::cerr << path << ": 0 features\n";
      continue;
    }
    std::vector<cv::Mat> rows;
    rows.reserve(static_cast<size_t>(desc.rows));
    for (int r = 0; r < desc.rows; ++r) {
      cv::Mat row = desc.row(r).clone();
      l2_normalize_row(row);
      rows.push_back(row);
    }
    std::cout << path << ": " << rows.size() << " features\n";
    training_features.push_back(std::move(rows));
  }

  if (training_features.empty()) {
    std::cerr << "no descriptors extracted\n";
    return 1;
  }

  std::cout << "training DBoW2 FSIFT vocab k=" << opt.k << " L=" << opt.levels
            << " from " << training_features.size() << " images...\n";
  SiftVocab vocab(opt.k, opt.levels);
  vocab.create(training_features);

  // Some DBoW2 builds return bool; ROS/Debian libdbow2 returns void.
  vocab.saveToBinaryFile(opt.out_path);
  if (!fs::exists(opt.out_path) || fs::file_size(opt.out_path) == 0) {
    std::cerr << "failed to write " << opt.out_path << "\n";
    return 1;
  }
  std::cout << "wrote " << opt.out_path << " (" << vocab.size() << " words)\n";
  std::cout << "Note: provisional integration vocab; Phase 5 retunes quality on target HW.\n";
  return 0;
}
