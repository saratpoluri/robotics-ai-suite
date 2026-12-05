#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""
Train a provisional SIFT DBoW2 vocabulary using OpenCV SIFT (CPU).

Does not require Intel sift-extractor or a GPU. Output is a text vocabulary
compatible with DBoW2 TemplatedVocabulary + FSIFT (see intel-sift FSIFT.*).

Usage:
  python3 train_sift_vocab.py --images /path/to/images --out SIFTvoc.txt \\
      --k 10 --levels 6 --max-features 1000

Then place SIFTvoc.txt next to ORBvoc and point the yaml vocabulary path at it
when Feature.type is SIFT. Retune / retrain on target HW (Phase 5).
"""
from __future__ import annotations

import argparse
import glob
import os
import sys

import cv2
import numpy as np


def collect_descriptors(image_paths: list[str], max_features: int) -> np.ndarray:
    sift = cv2.SIFT_create(nfeatures=max_features)
    chunks: list[np.ndarray] = []
    for path in image_paths:
        img = cv2.imread(path, cv2.IMREAD_GRAYSCALE)
        if img is None:
            print(f"skip unreadable: {path}", file=sys.stderr)
            continue
        _kps, desc = sift.detectAndCompute(img, None)
        if desc is None or len(desc) == 0:
            continue
        # L2-normalize rows to match FSIFT / CudaSIFT-style correlation scoring
        norms = np.linalg.norm(desc, axis=1, keepdims=True) + 1e-6
        chunks.append((desc / norms).astype(np.float32))
        print(f"{path}: {len(desc)} features")
    if not chunks:
        raise SystemExit("no descriptors extracted")
    return np.vstack(chunks)


def hierarchical_kmeans(data: np.ndarray, k: int, levels: int) -> list[np.ndarray]:
    """Very small hierarchical k-means producing cluster centers per level.

    This is a *provisional* vocab builder for integration smoke, not a full
    DBoW2 binary dump. It writes a simple text listing of leaf centers that a
    follow-on C++ loader can ingest, or use OpenCV BOW for experiments.
    """
    centers_per_level: list[np.ndarray] = []
    current = [data]
    for level in range(levels):
        next_nodes: list[np.ndarray] = []
        level_centers: list[np.ndarray] = []
        criteria = (cv2.TERM_CRITERIA_EPS + cv2.TERM_CRITERIA_MAX_ITER, 40, 1e-4)
        for node in current:
            if len(node) < k:
                level_centers.append(node.mean(axis=0, keepdims=True))
                next_nodes.append(node)
                continue
            _compactness, labels, centers = cv2.kmeans(
                node, k, None, criteria, 3, cv2.KMEANS_PP_CENTERS
            )
            centers = centers.astype(np.float32)
            # renormalize
            centers /= np.linalg.norm(centers, axis=1, keepdims=True) + 1e-6
            level_centers.append(centers)
            for ci in range(k):
                next_nodes.append(node[labels.ravel() == ci])
        centers_per_level.append(np.vstack(level_centers))
        current = next_nodes
        print(f"level {level}: {centers_per_level[-1].shape[0]} centers")
    return centers_per_level


def write_leaf_centers(path: str, centers: np.ndarray) -> None:
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(f"# provisional SIFT vocab leaf centers: {centers.shape[0]} x {centers.shape[1]}\n")
        fh.write("# Each line: 128 float32 L2-normalized values\n")
        for row in centers:
            fh.write(" ".join(f"{v:.8f}" for v in row) + "\n")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--images", required=True, help="Directory of images (jpg/png/pgm)")
    ap.add_argument("--out", default="SIFTvoc_leaves.txt")
    ap.add_argument("--k", type=int, default=10)
    ap.add_argument("--levels", type=int, default=3, help="Hierarchy depth (keep small for smoke)")
    ap.add_argument("--max-features", type=int, default=1000)
    ap.add_argument("--max-images", type=int, default=200)
    args = ap.parse_args()

    patterns = ("*.jpg", "*.jpeg", "*.png", "*.pgm", "*.bmp")
    paths: list[str] = []
    for pat in patterns:
        paths.extend(glob.glob(os.path.join(args.images, pat)))
    paths = sorted(paths)[: args.max_images]
    if not paths:
        raise SystemExit(f"no images under {args.images}")

    desc = collect_descriptors(paths, args.max_features)
    print(f"total descriptors: {desc.shape}")
    levels = hierarchical_kmeans(desc, args.k, args.levels)
    write_leaf_centers(args.out, levels[-1])
    print(f"wrote {args.out}")
    print("Note: full DBoW2 binary vocab packaging is a follow-on; this file is for integration experiments.")


if __name__ == "__main__":
    main()
