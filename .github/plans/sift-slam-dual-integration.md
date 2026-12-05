# SIFT SLAM: dual integration plan (ORB-SLAM3 + Collaborative SLAM)

## Overview

Harden Intel sift-extractor as a shared GPU primitive, integrate it into the ORB-SLAM3 sample for paper-style SIFT V-SLAM evaluation (GPL path), then add a compile-time SIFT variant of Collaborative SLAM for the Apache commercial path—keeping ORB as the default everywhere.

**This machine is not the target optimization platform.** Phases 0–4 deliver **functionality and integration** (build, wire-up, correctness, packaging, docs). **Performance tuning, Arc real-time budgets, and SKU-specific optimization happen in Phase 5 after the code moves to target HW.**

## Status (2026-04-05)

Scaffold for Phases 0–4 is in tree. This workstation had **no OpenCL headers**, so full compile/link/smoke of GPU sift-extractor + EuRoC/Collab bring-up was not run here. Phase 5 (Arc tuning) remains blocked on target HW by design.

| Area | Delivered | Still open (pre-HW functionality) |
| --- | --- | --- |
| `sift-extractor` (edge-ai-libraries) | octave/layer, mask filter, `match.hpp`, OpenCL `debian/`, host_match test | Build/install where OpenCL ICD exists |
| ORB-SLAM3 sample | `intel-sift/` extractor+matcher, apply script, `WITH_SIFT_EXTRACTOR`, license notes | Tracking/Frame/BoW wiring, provisional SIFTvoc, EuRoC smoke |
| Collaborative SLAM | `USE_SIFT_EXTRACTOR`, `sift_orb_compat`, L2 distance remap, `SiftDescriptor.msg` | Vocab file, wire serialization, `-sift` deb variant, launch example |
| Docs | Dual-integration plan + [smoke checklist](sift-slam-integration-smoke.md) | Fill checklist checkboxes after first OpenCL build |

## Todos

- [x] **phase0-baseline** — ORB_SLAM3 sources available; license postures documented in sample + Collab READMEs
- [x] **phase1-sift-api** — sift-extractor: octave/layer, mask filter, `match.hpp`, OpenCL `debian/`, host_match test, SLAM consumer notes
- [x] **phase2-orbslam3** — `intel-sift/` SIFTextractor+SIFTmatcher + apply script + `WITH_SIFT_EXTRACTOR` CMake (Tracking/BoW/EuRoC smoke still open — needs libsift + fuller wiring)
- [x] **phase3-collab-slam** — `USE_SIFT_EXTRACTOR` + `sift_orb_compat`, L2 distance remap, `SiftDescriptor.msg` (vocab artifact / full msg wire / `-sift` deb variant still open)
- [x] **phase4-docs-integration** — Docs + [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md)
- [ ] **pre-hw-opencl-bringup** — On a machine with OpenCL: install libsift-extractor-dev; finish ORB-SLAM3 Tracking/BoW + Collab vocab/wire/`-sift`; run smoke checklist
- [ ] **phase5-target-hw-tuning** — On target HW: Arc timing, threshold/vocab retune, optional affine σ / specular masks / SYCL path; ORB vs SIFT coverage/merge/reloc/Hz campaign

## Goal

Ship Intel GPU SIFT as an alternate visual front-end for two consumers:

- **[orb-slam3-sample](../../src/pipelines/orb-slam3-sample)** — research / paper-comparable multi-map V-SLAM (inherits ORB-SLAM3 **GPLv3**; commercial closed-source still needs Zaragoza license).
- **[collaborative-slam](../../src/components/collaborative-slam)** — product / Apache-2.0 multi-robot path (`-sift` package variant beside CPU ORB and `-lze`).

Shared primitive stays in **edge-ai-libraries** `libraries/sift-extractor` (Apache-2.0). Consumer-specific SLAM glue stays in each consumer so GPL never contaminates Collab-SLAM.

```mermaid
flowchart LR
  subgraph eal [edge-ai-libraries]
    SIFT[sift-extractor OpenCL/SYCL]
  end
  subgraph ras [robotics-ai-suite]
    ORB3[orb-slam3-sample GPL]
    CSLAM[collaborative-slam Apache]
  end
  SIFT --> ORB3
  SIFT --> CSLAM
```

## Defaults locked for this plan

- **Early-phase focus:** functionality and integration only—APIs, build/package wiring, descriptor/BoW paths, message formats, smoke tests that prove SIFT runs end-to-end.
- **Deferred to target HW (Phase 5):** kernel/backend selection for speed, NNDR and inlier threshold retuning, vocabulary quality campaigns, real-time frame-rate budgets, Arc vs iGPU comparisons, SYCL vs OpenCL bake-off.
- **Backend for packaging/CI consumers:** OpenCL-primary debs/installs so gcc/`dpkg-buildpackage`/`colcon` do not require `icpx`. SYCL remains available but is not optimized in early phases.
- **BoW strategy (paper-aligned):** keep DBoW2 **candidate retrieval** with a **new SIFT vocabulary**; replace direct-index / Hamming verification with **GPU or host BF + NNDR**, expanding to query KF + 2 covisibles for merge verification. Initial vocab may be provisional; quality retune is Phase 5.
- **Collab-SLAM selection:** compile-time `USE_SIFT_EXTRACTOR` (mutually exclusive with `USE_GPU_LEVEL_ZERO`), mirroring today’s Level Zero pattern—not a runtime mix of ORB and SIFT in one process.
- **Scope of v1 algorithms:** general robotics SIFT V-SLAM (place recognition / merge / reloc plumbing). Endoscopy-only knobs (specular masks, affine `σ`) stay in Phase 5.
- **Success metrics (Phases 0–4):** builds green; SIFT path selectable; extract→match→track→(reloc/merge hooks) execute without crash; tracker/server agree on feature type; docs and license callouts correct.
- **Success metrics (Phase 5, target HW):** EuRoC/TUM (and optionally C3VD) coverage, merge/reloc counts, tracking Hz vs ORB baseline on Arc.

## Phase 0 — Prerequisites and inventory

- Init ORB-SLAM3 submodule: `src/pipelines/orb-slam3-sample/ORB_SLAM3` (currently empty; gitlink in [.gitmodules](../../.gitmodules)).
- Confirm legal posture in docs: ORB-SLAM3 path = GPL/sample; Collab-SLAM+SIFT = Apache product path; SIFT patent expired; CudaSift MIT lineage already noted in sift-extractor `third_party_programs.txt`.
- Baseline: build ORB-SLAM3 sample as today; build Collab-SLAM CPU and (if available) `-lze`; build sift-extractor OpenCL (compile/link check is enough; no perf gate).

## Phase 1 — Harden sift-extractor for SLAM consumers

Repo: `edge-ai-libraries/libraries/sift-extractor`

Make the library a dependable shared dependency before either SLAM lands. **API completeness and packaging only—no SKU tuning.**

1. **API gaps to close**
   - Expose `octave`/`layer` on `SiftFeature` (or documented mapping from `scale`).
   - Optional mask / ROI on extract (or documented post-filter helper).
   - Backend-agnostic C++ `match(query, train, ratio)` + mutual/bidirectional helper (OpenCL `OpenCLMatcher` + host fallback; SYCL when ready).
   - Mutex/docs for thread use; clear “one Extractor per resolution” contract.
2. **Packaging**
   - OpenCL-only consumer package path that does **not** force `-fsycl` / `icpx` on linkers.
   - Debian packaging + APT metadata patterned after `orb-extractor` / `liborb-lze` so Collab-SLAM and the sample can `Build-Depends` it.
   - Keep OpenCV adapter optional (`SIFT_BUILD_OPENCV_ADAPTER=ON`) for ORB-SLAM3 glue.
3. **Do not** put ORB-SLAM3 or univloc types inside this library.

## Phase 2 — ORB-SLAM3 sample: SIFT front-end (paper path)

Repo: [src/pipelines/orb-slam3-sample](../../src/pipelines/orb-slam3-sample)

Work as **new patches** on the submodule (continue existing `patches/0001`–`0005` series), not a fork outside the sample. **Prove the SIFT code path works; do not chase real-time or paper numbers on this machine.**

1. **Feature frontend**
   - Add `SIFTextractor` (or abstract `FeatureExtractor`) calling `sift_extractor::Extractor` + OpenCV adapters.
   - Wire construction in `Tracking` / settings; yaml `Feature.type: ORB|SIFT` and backend (`opencl`/`auto`).
   - Map SIFT scale → ORB-SLAM3 octave / `mvScaleFactors` / sigma tables.
2. **Matching**
   - Extend `ORBmatcher` paths for float128 L2 + ratio test when SIFT is on; keep Hamming ORB path.
   - Use library BF for dense pair matching (init, place-recognition verify); keep projection-guided search on CPU candidate sets.
3. **Vocabulary / place recognition**
   - Add DBoW2 `FSIFT` (float descriptor) + provisional `SIFTvoc` artifact under `/opt/intel/orb-slam3/` (good enough to exercise retrieval; retune on target HW).
   - Place recognition: DBoW2 retrieve candidates → bidirectional BF on 3D-associated keypoints → Sim3 RANSAC (query + 2 covisibles); drop final 3-KF verify only if maps are tiny (configurable).
4. **Init / reloc**
   - Monocular init: BF within disparity window; optional ellipse-area gate as config.
   - Reloc: BF 2D–3D + PnP as in paper; thresholds exposed as yaml (defaults functional, not tuned).
5. **Build / package**
   - CMake `WITH_SIFT_EXTRACTOR`; debian Depends on sift-extractor OpenCL package.
   - Document GPL + commercial-contact notice next to SIFT instructions in [README](../../src/pipelines/orb-slam3-sample/README.md) and user-guide ORB_VSLAM page.
6. **Validate (functional)** — EuRoC mono smoke: SIFT mode starts, tracks some frames, does not crash; reloc/merge hooks reachable. No Hz or ATE gate here.

## Phase 3 — Collaborative SLAM: SIFT variant (product path)

Repo: [src/components/collaborative-slam](../../src/components/collaborative-slam)

Mirror `USE_GPU_LEVEL_ZERO` / `liborb-lze` patterns from [cmake/univloc_setup.cmake](../../src/components/collaborative-slam/cmake/univloc_setup.cmake) and package CMakeLists. **Integration correctness first.**

1. **CMake**
   - `option(USE_SIFT_EXTRACTOR OFF)`; reject combo with `USE_GPU_LEVEL_ZERO`.
   - `find_package(sift_extractor)` in `univloc_slam` / `univloc_tracker` / `univloc_server` like `orblze`.
2. **Extractor abstraction**
   - Introduce a thin `feature_extractor` interface used by [feature_extraction_module](../../src/components/collaborative-slam/src/univloc_tracker/src/tracker/feature_extraction_module.cc) and [frame.cc](../../src/components/collaborative-slam/src/univloc_slam/data/frame.cc).
   - Backends: CPU ORB (default), `liborb-lze`, SIFT. Stop overloading the `orb_extractor` name for SIFT.
3. **Descriptor / matching / BoW**
   - Distance policy: Hamming vs L2 behind one API; SIFT thresholds as named constants/yaml (functional defaults).
   - SIFT DBoW2 vocabulary + config default (e.g. `sift_vocab.dbow2`)—provisional until Phase 5.
   - Loop / reloc / merge modules keep BoW retrieval; verification uses BF+NNDR where Hamming `bow_tree` was used for SIFT builds.
4. **ROS messages (wire format)**
   - Today [Descriptor.msg](../../src/components/collaborative-slam/src/univloc_msgs/msg/Descriptor.msg) is `uint8[32]`.
   - Add `SiftDescriptor.msg` (`float32[128]`) and a `feature_type` on Keyframe/Landmark (or parallel fields). ORB deployments keep using `Descriptor[]` only.
   - Tracker and server **must** be the same `-sift` build; validate at connect time.
5. **Packaging**
   - `-sift` PROVIDES/CONFLICTS/REPLACES + `.links` for humble/jazzy/lyrical (same pattern as `-lze`), Depends on sift-extractor.
   - Avoid the workshop trap where generic CPU packages “provide” the accelerator name without the real backend.
6. **Docs / workshop**
   - README install flag, troubleshooting, and a SIFT tracker/server launch example; workshop optional follow-on.
7. **Validate (functional)** — tracker+server `-sift` bring-up; features flow; BoW load; no cross-ORB/SIFT wire mismatch.

## Phase 4 — Docs and integration checklist (suite)

- User-guide: architecture note that SIFT front-end lives in libraries; ORB-SLAM3 sample vs Collab-SLAM product paths and **license callout**.
- Integration smoke checklist (build flags, packages, launch args, expected log lines)—not a performance report.
- Optional: stub hooks or scripts for later benchmarks (reuse Collab-SLAM [benchmark](../../src/components/collaborative-slam/benchmark) layout) **without** running a target-HW campaign here.
- No unverified endoscopy accuracy claims; cite paper as motivation only.

## Phase 5 — Target-HW tuning and optional hardening

**Run after moving the code to the target platform (Intel Arc / product SKU).**

- Timing budgets: extract, match, tracking, place recognition vs real-time FPS.
- Retune NNDR, inlier gates, keyframe policy, and SIFT vocabulary on representative data.
- ORB vs SIFT coverage, merges, relocs, ATE/Hz campaign (EuRoC/TUM; optionally C3VD).
- Affine observation noise `σ = k·l + σ₀` as yaml if needed.
- Intensity / border masks for specular scenes if needed.
- SYCL vs OpenCL bake-off for production backend choice.
- Runtime `feature_type` only if product later requires one binary (still out of early scope).

## Workstream order and ownership

| Order | Workstream | Repo | Focus |
| --- | --- | --- | --- |
| 1 | sift-extractor SLAM-ready API + OpenCL deb | edge-ai-libraries | Integration |
| 2 | ORB-SLAM3 SIFT patches + provisional vocab + smoke | robotics-ai-suite | Integration |
| 3 | Collab-SLAM `-sift` variant + msgs | robotics-ai-suite | Integration |
| 4 | Docs, license messaging, smoke checklist | robotics-ai-suite (+ library README) | Integration |
| 5 | Perf/vocab/threshold tuning + optional algo knobs | both, on target HW | Optimization |

## Explicit non-goals (Phases 0–4)

- Replacing ORB as Collab-SLAM default.
- Closed-source redistribution of ORB-SLAM3 without Zaragoza commercial terms.
- Bit-exact reproduction of CudaSIFT-SLAM EndoMapper numbers.
- Putting full SLAM inside edge-ai-libraries.
- **Performance optimization or claiming real-time on non-target HW.**
- Final vocabulary / threshold bake for product SKUs (Phase 5).

## Risk register

- **Descriptor/BoW blast radius** in Collab-SLAM (matchers, map I/O, msgs)—largest engineering cost; mitigate with compile-time variant and parallel SIFT message fields.
- **Provisional vocabulary** may make early place recognition look weak—expected until Phase 5; do not block integration on merge rates.
- **sift-extractor maturity** (static libs, thread model, no octave)—Phase 1 is a hard gate for integration, not for perf.
- **License confusion**—every ORB-SLAM3 SIFT doc must state GPL/commercial fee; Collab path is the shippable one.
- **False perf conclusions on this machine**—do not use early-phase timings to pick OpenCL vs SYCL or to gate merges.

## References

- Motivation paper: [CudaSIFT-SLAM (arXiv:2405.16932)](https://arxiv.org/abs/2405.16932)
- Primitive: `edge-ai-libraries/libraries/sift-extractor`
- ORB GPU packaging pattern: `edge-ai-libraries/libraries/robotics-ai-libraries/orb-extractor`
