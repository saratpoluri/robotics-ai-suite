# SIFT SLAM: dual integration plan (ORB-SLAM3 + Collaborative SLAM)

## Overview

Harden Intel sift-extractor as a shared GPU primitive, integrate it into the ORB-SLAM3 sample for paper-style SIFT V-SLAM evaluation (GPL path), then add a compile-time SIFT variant of Collaborative SLAM for the Apache commercial path—keeping ORB as the default everywhere.

**This machine is not the target optimization platform.** Phases 0–4 deliver **functionality and integration** (build, wire-up, correctness, packaging, docs). **Performance tuning, Arc real-time budgets, and SKU-specific optimization happen in Phase 5 after the code moves to target HW.**

## Status (2026-12-06)

**Phases 0–4 CPU-only work is committed** on `feat/full-sift-slam`. **OpenCL ICD bring-up is in progress on lab host `intel-fst`** (`fst@10.91.82.86`, Panther Lake Arc B390, Intel OpenCL ICD). Host proxy: `proxy-dmz.intel.com:912` (use host/env proxy on lab machines; workstation Cursor sandbox proxy does not resolve Intel DMZ names).

| Area | Done without OpenCL/Arc | OpenCL ICD (`intel-fst`) | Needs Arc (Phase 5) |
| --- | --- | --- | --- |
| `sift-extractor` (edge-ai-libraries) | API gaps, `match.hpp`, OpenCL `debian/`, host_match sources | **Done:** OpenCL-only CMake build + user-prefix install; ctest **11/11**; `extract_and_match opencl` OK. Deb package not yet built (`debian/` still open). | Perf bake |
| ORB-SLAM3 sample | `intel-sift/` + `0006` wiring, apply script, FSIFT, vocab train, host matcher, GPL callout | **Mostly done:** `-DWITH_SIFT_EXTRACTOR=ON` links; `SIFTextractor`/`SIFTmatcher` in `libORB_SLAM3.so`; mono starts with `Feature.type: SIFT (backend=opencl)`; standalone extract 1000 kps. **Open:** real EuRoC track (ethz download 504 via proxy); empty-map `SaveTrajectoryEuRoC` segfault after Shutdown. | Timing / vocab / threshold retune |
| Collaborative SLAM | `USE_SIFT_EXTRACTOR`, wire/msgs/JSON/`-sift` packaging | **Blocked:** no ROS / `colcon` on `intel-fst` or `arc` | Threshold/vocab campaign |
| Docs | Plan + [smoke checklist](sift-slam-integration-smoke.md) + consumer READMEs | Checklist updated for ICD progress | Perf report (out of early scope) |

### Lab bring-up notes (`intel-fst`)

| Path on lab host | Role |
| --- | --- |
| `~/work/install/sift-extractor` | CMake install prefix (`PKG_CONFIG_PATH` / `CMAKE_PREFIX_PATH`) |
| `~/work/install/Pangolin` | User-built Pangolin (no sudo) |
| `~/work/sysroot` | Extracted debs (Eigen, Boost, OpenSSL headers, GL, …) |
| `~/work/robotics-ai-suite/.../ORB_SLAM3` | Patched upstream tree + Release build with SIFT |
| `~/work/edge-ai-libraries/libraries/sift-extractor` | Synced OpenCL sources + `build-opencl` |

SSH multiplex: `~/SIFT/sift-ssh-control/control-all.sh` (`intel-fst`, `arc`).

### Key artifacts (robotics-ai-suite)

| Path | Role |
| --- | --- |
| [intel-sift/](../../src/pipelines/orb-slam3-sample/intel-sift/) | SIFTextractor/matcher, FSIFT, vocab train script, host test, apply script |
| [intel-sift/patches/0006-intel-sift-frontend-wiring.patch](../../src/pipelines/orb-slam3-sample/intel-sift/patches/0006-intel-sift-frontend-wiring.patch) | Frame/Tracking/ORBmatcher + `WITH_SIFT_EXTRACTOR` (do **not** commit dirty upstream submodule) |
| [descriptor_codec.h](../../src/components/collaborative-slam/src/univloc_slam/data/descriptor_codec.h) | ORB/SIFT landmark/keyframe wire helpers |
| [SiftDescriptor.msg](../../src/components/collaborative-slam/src/univloc_msgs/msg/SiftDescriptor.msg) + `feature_type` on Keyframe/Landmark | Wire format |
| `univloc-*-sift` PROVIDES + `*-univloc-slam-sift.links` | Packaging stubs (humble/jazzy/lyrical) |
| [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md) | Checkbox smoke list |

### What’s left (ordered)

1. **Finish OpenCL ICD bring-up**
   - Real EuRoC (or TUM) mono **track** smoke once a dataset is on-lab (not via ethz through broken proxy).
   - Optional: `debian/` → `libsift-extractor-dev` debs (CMake prefix already unblocks consumers).
   - Collab: install ROS + `colcon` `-DUSE_SIFT_EXTRACTOR=ON`; tracker/server smoke.
2. **Target Arc / SKU (Phase 5)** — timing, NNDR/inlier/vocab retune, ORB vs SIFT campaign (`arc` host also has OpenCL ICD).

### ICD bring-up fixes captured in-tree (this commit)

- FSIFT `toMat32F` uses `.copyTo` (was `->`).
- `SIFTextractor` includes `opencv2/imgproc.hpp`.
- `0006` / apply script: plain `target_link_libraries`, `mstrSettingFile` for Settings path, C++14 for Pangolin, keep `intel-sift` sources synced into `ORB_SLAM3/`.
- Companion **edge-ai-libraries** changes (separate repo): host match ambiguity aligned with OpenCL/SYCL; `sift_extractorConfig.cmake.in` `find_dependency(OpenCL)`; host_match test uses ≥2 features/side.

## Todos

- [x] **phase0-baseline** — ORB_SLAM3 sources available; license postures documented in sample + Collab READMEs
- [x] **phase1-sift-api** — sift-extractor: octave/layer, mask filter, `match.hpp`, OpenCL `debian/`, host_match test, SLAM consumer notes
- [x] **phase2-orbslam3** — `intel-sift/` + apply/`0006` wiring + FSIFT + host matcher test + provisional vocab train script
- [x] **phase3-collab-slam** — `USE_SIFT_EXTRACTOR` + KF/LM wire encode/decode + `-sift` PROVIDES/links (full colcon needs libsift + ROS)
- [x] **phase4-docs-integration** — Docs + [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md)
- [x] **pre-hw-cpu-only** — All remaining work that needs neither OpenCL ICD nor Arc (`dd3cb25`)
- [ ] **pre-hw-opencl-bringup** — Partial on `intel-fst`: sift-extractor + ORB-SLAM3 SIFT link/start done; remaining: real EuRoC track, Collab `colcon`, optional deb packages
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

## Phase 0 — Prerequisites and inventory — **done**

- Init ORB-SLAM3 submodule: `src/pipelines/orb-slam3-sample/ORB_SLAM3` (gitlink in [.gitmodules](../../.gitmodules)).
- Legal posture documented: ORB-SLAM3 path = GPL/sample; Collab-SLAM+SIFT = Apache product path; SIFT patent expired; CudaSift MIT lineage noted in sift-extractor `third_party_programs.txt`.
- Local ORB_SLAM3 edits are applied via `intel-sift` patches/scripts; do not bump the upstream submodule pointer for SIFT work.

## Phase 1 — Harden sift-extractor for SLAM consumers — **ICD build done on intel-fst; deb optional**

Repo: `edge-ai-libraries/libraries/sift-extractor`

Make the library a dependable shared dependency before either SLAM lands. **API completeness and packaging only—no SKU tuning.**

1. **API gaps** — `octave`/`layer`, mask/ROI helper, backend-agnostic match + mutual helper, thread/resolution contract docs.
2. **Packaging** — OpenCL-only consumer path (no `icpx`); Debian patterned after `orb-extractor` / `liborb-lze`; optional OpenCV adapter.
3. **Do not** put ORB-SLAM3 or univloc types inside this library.

**Gate for consumers:** install `libsift-extractor-dev` **or** CMake user-prefix on an OpenCL ICD machine before ORB/Collab SIFT link smoke. **Met on `intel-fst` via CMake prefix.**

## Phase 2 — ORB-SLAM3 sample: SIFT front-end (paper path) — **link/start done; real EuRoC track open**

Repo: [src/pipelines/orb-slam3-sample](../../src/pipelines/orb-slam3-sample)

Work as **patches** on the submodule (series `patches/0001`–`0005` plus `intel-sift/patches/0006`), not a fork of upstream. **Prove the SIFT code path works; do not chase real-time or paper numbers here.**

| Item | State |
| --- | --- |
| `SIFTextractor` / `SIFTmatcher` + OpenCV adapter glue | Done (`intel-sift/`) |
| `Feature.type: ORB\|SIFT`, mono Tracking/Frame wiring, float `DescriptorDistance` | Done (`0006` + apply script fixes) |
| FSIFT + provisional vocab train (CPU OpenCV) | Done |
| Host matcher unit test | Done (passes without ICD) |
| Place-recog BF expand / init-reloc yaml gates | Scaffolded |
| `-DWITH_SIFT_EXTRACTOR=ON` link | **Done on intel-fst** |
| EuRoC mono start (SIFT mode) | **Done** (`Feature.type: SIFT`) |
| EuRoC mono track on real data | **Open** (dataset / proxy) |
| GPL + commercial-contact notice | Done (sample README) |

Apply: `cd src/pipelines/orb-slam3-sample && ./intel-sift/apply_sift_frontend.sh`

## Phase 3 — Collaborative SLAM: SIFT variant (product path) — **integration done; colcon blocked (no ROS)**

Repo: [src/components/collaborative-slam](../../src/components/collaborative-slam)

Mirror `USE_GPU_LEVEL_ZERO` / `liborb-lze` patterns. **Integration correctness first.**

| Item | State |
| --- | --- |
| `USE_SIFT_EXTRACTOR` (mutex with Level Zero) + `sift_orb_compat` | Done |
| L2 distance remap in matchers | Done |
| `SiftDescriptor.msg` + `feature_type` on Keyframe/Landmark | Done |
| Tracker encode + server decode (keyframes); landmark encode/decode both ways | Done |
| Connect-time feature_type mismatch errors | Done |
| JSON map I/O for float128 descriptors | Done |
| `-sift` PROVIDES/CONFLICTS/REPLACES + slam `.links` | Done |
| Vocab path notes in `tracker.yaml` / README | Done |
| `colcon` build + tracker/server `-sift` runtime smoke | **Open (needs ROS on ICD host)** |
| Full reloc/merge BF verification parity with paper | Partial — finish during ICD bring-up / Phase 5 |

Launch remains the same as ORB; front-end is compile-time only (`-DUSE_SIFT_EXTRACTOR=ON`).

## Phase 4 — Docs and integration checklist (suite) — **done (checklist kept current)**

- Consumer READMEs: license callouts; Collab SIFT build flag; intel-sift README.
- Integration smoke checklist: [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md).
- No unverified endoscopy accuracy claims; paper cited as motivation only.
- User-guide Sphinx page for SIFT architecture is optional follow-on if maintainers want it under `/development-stack/`.

## Phase 5 — Target-HW tuning and optional hardening — **not started**

**Run after moving the code to the target platform (Intel Arc / product SKU).** `arc` (`labrat@10.91.82.130`) is available with OpenCL ICD for this phase.

- Timing budgets: extract, match, tracking, place recognition vs real-time FPS.
- Retune NNDR, inlier gates, keyframe policy, and SIFT vocabulary on representative data.
- ORB vs SIFT coverage, merges, relocs, ATE/Hz campaign (EuRoC/TUM; optionally C3VD).
- Affine observation noise `σ = k·l + σ₀` as yaml if needed.
- Intensity / border masks for specular scenes if needed.
- SYCL vs OpenCL bake-off for production backend choice.
- Runtime `feature_type` only if product later requires one binary (still out of early scope).

## Workstream order and ownership

| Order | Workstream | Repo | Focus | Status |
| --- | --- | --- | --- | --- |
| 1 | sift-extractor SLAM-ready API + OpenCL deb | edge-ai-libraries | Integration | ICD CMake install done; deb optional |
| 2 | ORB-SLAM3 SIFT patches + provisional vocab + smoke | robotics-ai-suite | Integration | Link/start done on intel-fst; real EuRoC track open |
| 3 | Collab-SLAM `-sift` variant + msgs | robotics-ai-suite | Integration | Wire/packaging done; colcon blocked (no ROS) |
| 4 | Docs, license messaging, smoke checklist | robotics-ai-suite (+ library README) | Integration | Done / kept current |
| 5 | Perf/vocab/threshold tuning + optional algo knobs | both, on target HW | Optimization | Not started |

## Explicit non-goals (Phases 0–4)

- Replacing ORB as Collab-SLAM default.
- Closed-source redistribution of ORB-SLAM3 without Zaragoza commercial terms.
- Bit-exact reproduction of CudaSIFT-SLAM EndoMapper numbers.
- Putting full SLAM inside edge-ai-libraries.
- **Performance optimization or claiming real-time on non-target HW.**
- Final vocabulary / threshold bake for product SKUs (Phase 5).
- Committing a dirty `ORB_SLAM3` submodule pointer against upstream UZ-SLAMLab (use `intel-sift` patches instead).

## Risk register

- **Descriptor/BoW blast radius** in Collab-SLAM (matchers, map I/O, msgs)—largest engineering cost; mitigate with compile-time variant and parallel SIFT message fields.
- **Provisional vocabulary** may make early place recognition look weak—expected until Phase 5; do not block integration on merge rates.
- **sift-extractor maturity** (static libs, thread model)—Phase 1 ICD install is the hard gate for link smoke, not for perf (**cleared on intel-fst**).
- **License confusion**—every ORB-SLAM3 SIFT doc must state GPL/commercial fee; Collab path is the shippable one.
- **False perf conclusions on non-target HW**—do not use early-phase timings to pick OpenCL vs SYCL or to gate merges.
- **Lab env gaps**—ROS missing on current ICD hosts; ethz EuRoC fetch fails through Intel proxy (stage datasets locally).

## References

- Motivation paper: [CudaSIFT-SLAM (arXiv:2405.16932)](https://arxiv.org/abs/2405.16932)
- Primitive: `edge-ai-libraries/libraries/sift-extractor`
- ORB GPU packaging pattern: `edge-ai-libraries/libraries/robotics-ai-libraries/orb-extractor`
- Smoke checklist: [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md)
