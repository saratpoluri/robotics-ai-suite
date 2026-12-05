# SIFT SLAM integration smoke checklist (Phases 0–4)

Run on any machine with build deps. **Do not** treat timings as product gates.

## sift-extractor (edge-ai-libraries)

- [ ] Configure OpenCL-only: `-DSIFT_ENABLE_SYCL=OFF -DSIFT_ENABLE_OPENCL=ON -DSIFT_BUILD_OPENCV_ADAPTER=ON -DSIFT_BUILD_TESTS=ON`
- [ ] `ctest -R sift_extractor.host_match` passes (CPU; no GPU required)
- [ ] Headers install includes `match.hpp`; `SiftFeature` has `octave`/`layer`
- [ ] `debian/` builds OpenCL-primary packages without `icpx`

## ORB-SLAM3 sample (GPL path)

- [ ] `ORB_SLAM3` sources present; `./intel-sift/apply_sift_frontend.sh`
- [ ] Configure with `-DWITH_SIFT_EXTRACTOR=ON` after `libsift-extractor-dev` install
- [ ] Library links `SIFTextractor` / `SIFTmatcher`
- [ ] README license callout present
- [ ] Remaining: Tracking/Frame/BoW wiring + EuRoC smoke (pre-HW)

## Collaborative SLAM (Apache path)

- [ ] Configure with `-DUSE_SIFT_EXTRACTOR=ON` (not with `-DUSE_GPU_LEVEL_ZERO`)
- [ ] `univloc_slam` compiles `feature/sift/sift_orb_compat.*` and defines `USE_SIFT_FEATURES`
- [ ] Tracker includes sift compat header; distance remap in `match/base.h` active
- [ ] `SiftDescriptor.msg` present
- [ ] Tracker+server same build variant
- [ ] Remaining: SIFT vocab artifact, msg serialization path, launch example, full reloc/merge BF

## Stop here until target HW

Phase 5 on Arc / product SKU: timing budgets, NNDR/inlier/vocab retune, ORB vs SIFT campaign.
