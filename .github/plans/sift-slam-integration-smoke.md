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

- [ ] Configure OpenCL-only: `-DSIFT_ENABLE_SYCL=OFF -DSIFT_ENABLE_OPENCL=ON -DSIFT_BUILD_OPENCV_ADAPTER=ON -DSIFT_BUILD_TESTS=ON`
- [ ] `ctest -R sift_extractor.host_match` passes (CPU; no GPU required for that test)
- [ ] Headers install includes `match.hpp`; `SiftFeature` has `octave`/`layer`
- [ ] `debian/` builds OpenCL-primary packages without `icpx`

## ORB-SLAM3 sample (GPL path) — needs libsift + OpenCL ICD

- [x] `ORB_SLAM3` sources present; `./intel-sift/apply_sift_frontend.sh`
- [ ] Configure with `-DWITH_SIFT_EXTRACTOR=ON` after `libsift-extractor-dev` install
- [ ] Library links `SIFTextractor` / `SIFTmatcher`
- [x] README license callout present
- [ ] EuRoC mono smoke (SIFT mode starts / tracks)

## Collaborative SLAM (Apache path) — needs libsift + OpenCL ICD

- [ ] Configure with `-DUSE_SIFT_EXTRACTOR=ON` (not with `-DUSE_GPU_LEVEL_ZERO`)
- [ ] `univloc_slam` compiles `feature/sift/sift_orb_compat.*` and defines `USE_SIFT_FEATURES`
- [ ] Tracker+server same build variant; keyframe/landmark SIFT path exercised
- [ ] Load provisional SIFT vocab; reloc/merge hooks reachable

## Stop here until target HW

Phase 5 on Arc / product SKU: timing budgets, NNDR/inlier/vocab retune, ORB vs SIFT campaign.
