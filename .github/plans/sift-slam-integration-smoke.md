# SIFT SLAM integration smoke checklist (Phases 0–4)

Run on any machine with build deps. **Do not** treat timings as product gates.

## Done without OpenCL / Arc (this workstation)

- [x] ORB-SLAM3 `Feature.type` + Tracking/Frame mono wiring + float `DescriptorDistance` (in-tree / `intel-sift/patches/0006-…`)
- [x] `intel-sift` apply script + FSIFT + `train_sift_vocab.py` + EuRoC SIFT yaml notes
- [x] Host `test_sift_matcher_host` (OpenCV CPU) passes
- [x] Collab `USE_SIFT_EXTRACTOR` + `sift_orb_compat` + L2 remap + msgs + JSON map I/O
- [x] Collab Keyframe **and** Landmark SIFT wire encode/decode + `feature_type` connect checks
- [x] Collab `-sift` PROVIDES/CONFLICTS/REPLACES + `univloc-slam-sift.links` (humble/jazzy/lyrical)
- [x] Docs: plan, this checklist, Collab/ORB intel-sift READMEs

## sift-extractor (edge-ai-libraries) — needs OpenCL ICD

- [x] Configure OpenCL-only: `-DSIFT_ENABLE_SYCL=OFF -DSIFT_ENABLE_OPENCL=ON -DSIFT_BUILD_OPENCV_ADAPTER=ON -DSIFT_BUILD_TESTS=ON` (intel-fst, 2026-12-06)
- [x] `ctest -R sift_extractor.host_match` passes (and full OpenCL ctest 11/11)
- [x] Headers install includes `match.hpp`; `SiftFeature` has `octave`/`layer`
- [ ] `debian/` builds OpenCL-primary packages without `icpx` — **blocked:** `dpkg-checkbuilddeps` wants `debhelper` (`sudo apt install debhelper` on intel-fst); CMake user-prefix install already OK

## ORB-SLAM3 sample (GPL path) — needs libsift + OpenCL ICD

- [x] `ORB_SLAM3` sources present; `./intel-sift/apply_sift_frontend.sh`
- [x] Configure with `-DWITH_SIFT_EXTRACTOR=ON` after libsift install (user prefix on intel-fst)
- [x] Library links `SIFTextractor` / `SIFTmatcher` (symbols present in `libORB_SLAM3.so`)
- [x] README license callout present
- [x] SIFT mode **starts** (`Feature.type: SIFT (backend=opencl)`); standalone OpenCL extract OK (1000 kps)
- [x] Real mono **map/KF init** on TUM `freiburg1_xyz` (`~/work/datasets/tum/…`, via tum.de webshare; ethz EuRoC still 504). Headless `mono_tum` + `TUM1_SIFT.yaml`: “New Map created” with KFs/points (e.g. 260/284). **Sustained track not yet** — repeated “Fail to track local map” / resets (ORB baseline on same 200 frames: 1 map, 424 pts, OK). Phase 5 threshold/matcher retune. Skip SaveTrajectory on empty/unstable maps.

## Collaborative SLAM (Apache path) — needs libsift + OpenCL ICD

- [ ] Configure with `-DUSE_SIFT_EXTRACTOR=ON` (not with `-DUSE_GPU_LEVEL_ZERO`) — blocked: Ubuntu **26.04** on intel-fst/arc; no ROS/`colcon` in apt; no passwordless sudo. Sources **synced** to intel-fst.
- [ ] `univloc_slam` compiles `feature/sift/sift_orb_compat.*` and defines `USE_SIFT_FEATURES`
- [ ] Tracker+server same build variant; keyframe/landmark SIFT path exercised
- [ ] Load provisional SIFT vocab; reloc/merge hooks reachable

## Stop here until target HW

Phase 5 on Arc / product SKU: timing budgets, NNDR/inlier/vocab retune (needed for sustained SIFT track), ORB vs SIFT campaign.
