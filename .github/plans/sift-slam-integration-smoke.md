# SIFT SLAM integration smoke checklist (Phases 0–4)

Run on any machine with build deps. **Do not** treat timings as product gates.

**Primary ICD / Collab host:** `arc` (`labrat@10.91.82.130`, Ubuntu 24.04, Intel Arc OpenCL).  
**Prior ORB real-seq smoke:** `intel-fst` (kept; not re-run on arc).

## Done without OpenCL / Arc (this workstation)

- [x] ORB-SLAM3 `Feature.type` + Tracking/Frame mono wiring + float `DescriptorDistance` (in-tree / `intel-sift/patches/0006-…`)
- [x] `intel-sift` apply script + FSIFT + `train_sift_vocab.py` + EuRoC SIFT yaml notes
- [x] Host `test_sift_matcher_host` (OpenCV CPU) passes
- [x] Collab `USE_SIFT_EXTRACTOR` + `sift_orb_compat` + L2 remap + msgs + JSON map I/O
- [x] Collab Keyframe **and** Landmark SIFT wire encode/decode + `feature_type` connect checks
- [x] Collab `-sift` PROVIDES/CONFLICTS/REPLACES + `univloc-slam-sift.links` (humble/jazzy/lyrical)
- [x] Docs: plan, this checklist, Collab/ORB intel-sift READMEs

## sift-extractor (edge-ai-libraries) — needs OpenCL ICD

- [x] Configure OpenCL-only: `-DSIFT_ENABLE_SYCL=OFF -DSIFT_ENABLE_OPENCL=ON -DSIFT_BUILD_OPENCV_ADAPTER=ON -DSIFT_BUILD_TESTS=ON` (**arc**, 2026-12-06; also earlier on intel-fst)
- [x] `ctest` **11/11** on arc (incl. `sift_extractor.host_match`); device `Intel(R) Arc(TM) Graphics`
- [x] Headers install includes `match.hpp`; `SiftFeature` has `octave`/`layer` (`~/work/install/sift-extractor`)
- [x] `extract_and_match` OpenCL smoke + `time_sift_extract` (~2.8 ms median synthetic 640×480 on arc)
- [ ] `debian/` builds OpenCL-primary packages without `icpx` — **blocked:** needs `sudo apt install debhelper` on arc; CMake user-prefix already OK

## ORB-SLAM3 sample (GPL path) — prior on intel-fst

- [x] `ORB_SLAM3` sources present; `./intel-sift/apply_sift_frontend.sh`
- [x] Configure with `-DWITH_SIFT_EXTRACTOR=ON` after libsift install (user prefix on **intel-fst**)
- [x] Library links `SIFTextractor` / `SIFTmatcher` (symbols present in `libORB_SLAM3.so`)
- [x] README license callout present
- [x] SIFT mode **starts** (`Feature.type: SIFT (backend=opencl)`); standalone OpenCL extract OK
- [x] Real mono **map/KF init** on TUM `freiburg1_xyz` (**intel-fst**). Headless `mono_tum` + `TUM1_SIFT.yaml`: “New Map created” with KFs/points. **Sustained track not yet** — Phase 5 threshold/matcher retune. Skip SaveTrajectory on empty/unstable maps.
- [ ] Re-run ORB on arc — **skipped** (intel-fst covers; arc focused on Collab + libsift)

## Collaborative SLAM (Apache path) — needs libsift + ROS on arc

- [x] Sources synced to arc `~/work/robotics-ai-suite/src/components/collaborative-slam`
- [x] Configure/build with `-DUSE_SIFT_EXTRACTOR=ON` (not `-DUSE_GPU_LEVEL_ZERO`) on arc `~/work/collab_ws` (ROS Jazzy; CMAKE_PREFIX_PATH includes `~/work/install/sift-extractor` + `~/work/install/dbow2` + sysroot)
- [x] `univloc_slam` compiles `feature/sift/sift_orb_compat.*` and defines `USE_SIFT_FEATURES` (confirmed in build flags + `nm`)
- [x] Tracker+server same SIFT build; OpenCL SIFT symbols present in `univloc_tracker_ros` / `univloc_server`; server process starts; tracker reaches camera_info wait (needs `AMENT_PREFIX_PATH` incl. sysroot for `image_transport`)
- [x] Load provisional SIFT vocab; reloc/merge hooks reachable (load smoke only)
  - In-tree: FSIFT `bow_vocabulary` for `USE_SIFT_FEATURES`; trainer `tools/create_sift_dbow2_vocab/` → `~/work/vocab/sift_vocab.dbow2` (**149K**, k=10/L=3, 1000 words from TUM `fr1/xyz` RGB subset); `univloc_tracker/config/tracker_sift.yaml`
  - **arc 2026-12-07:** rebuilt Collab with FSIFT BoW; `univloc_server` logged `loading SIFT (FSIFT) vocabulary: /home/labrat/work/vocab/sift_vocab.dbow2`, created Server node, no wrong-vocab / crash (timeout kill). Reloc/merge quality still Phase 5.

## Stop here until target HW

Phase 5 on Arc / product SKU: timing budgets, NNDR/inlier/vocab retune (needed for sustained SIFT track), ORB vs SIFT campaign.
