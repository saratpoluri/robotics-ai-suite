# SIFT SLAM: dual integration plan (ORB-SLAM3 + Collaborative SLAM)

## Overview

Harden Intel sift-extractor as a shared GPU primitive, integrate it into the ORB-SLAM3 sample for paper-style SIFT V-SLAM evaluation (GPL path), then add a compile-time SIFT variant of Collaborative SLAM for the Apache commercial path—keeping ORB as the default everywhere.

**This machine is not the target optimization platform.** Phases 0–4 deliver **functionality and integration** (build, wire-up, correctness, packaging, docs). **Performance tuning, Arc real-time budgets, and SKU-specific optimization happen in Phase 5 after the code moves to target HW.**

## Status (2026-12-05)

**Phases 0–4 CPU-only / no-ICD work is complete and committed** on `feat/full-sift-slam` (`32cfccf` scaffold, `dd3cb25` CPU-only finish). This workstation has **no OpenCL ICD/headers**, so GPU sift-extractor install, ORB-SLAM3/Collab link, and EuRoC/runtime smoke are still open. Phase 5 stays blocked on Arc / product SKU.

| Area | Done without OpenCL/Arc | Needs OpenCL ICD | Needs Arc (Phase 5) |
| --- | --- | --- | --- |
| `sift-extractor` (edge-ai-libraries) | API gaps, `match.hpp`, OpenCL `debian/`, host_match sources | Configure/build/install + ICD smoke | Perf bake |
| ORB-SLAM3 sample | `intel-sift/` + `0006` wiring patch, apply script, FSIFT, `train_sift_vocab.py`, host matcher test (passes), EuRoC yaml notes, GPL callout | `-DWITH_SIFT_EXTRACTOR=ON` link + EuRoC mono smoke | Timing / vocab / threshold retune |
| Collaborative SLAM | `USE_SIFT_EXTRACTOR`, `sift_orb_compat`, L2 remap, msgs, KF+LM wire + `feature_type` checks, JSON map I/O, `-sift` PROVIDES/links, tracker.yaml notes | `colcon` `-DUSE_SIFT_EXTRACTOR=ON` + tracker/server bring-up | Threshold/vocab campaign |
| Docs | This plan + [smoke checklist](sift-slam-integration-smoke.md) + consumer READMEs | Tick remaining ICD boxes on checklist | Perf report (out of early scope) |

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

1. **OpenCL ICD host** — build/install `libsift-extractor-dev`; run remaining boxes in the smoke checklist.
2. **Target Arc / SKU (Phase 5)** — timing, NNDR/inlier/vocab retune, ORB vs SIFT campaign.

## Todos

- [x] **phase0-baseline** — ORB_SLAM3 sources available; license postures documented in sample + Collab READMEs
- [x] **phase1-sift-api** — sift-extractor: octave/layer, mask filter, `match.hpp`, OpenCL `debian/`, host_match test, SLAM consumer notes
- [x] **phase2-orbslam3** — `intel-sift/` + apply/`0006` wiring + FSIFT + host matcher test + provisional vocab train script (EuRoC GPU smoke needs ICD)
- [x] **phase3-collab-slam** — `USE_SIFT_EXTRACTOR` + KF/LM wire encode/decode + `-sift` PROVIDES/links (full colcon needs libsift)
- [x] **phase4-docs-integration** — Docs + [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md)
- [x] **pre-hw-cpu-only** — All remaining work that needs neither OpenCL ICD nor Arc (`dd3cb25`)
- [ ] **pre-hw-opencl-bringup** — On a machine with OpenCL ICD: install libsift-extractor-dev; link ORB-SLAM3 + Collab `-sift`; run remaining smoke boxes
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

## Phase 1 — Harden sift-extractor for SLAM consumers — **sources done; ICD build pending**

Repo: `edge-ai-libraries/libraries/sift-extractor`

Make the library a dependable shared dependency before either SLAM lands. **API completeness and packaging only—no SKU tuning.**

1. **API gaps** — `octave`/`layer`, mask/ROI helper, backend-agnostic match + mutual helper, thread/resolution contract docs.
2. **Packaging** — OpenCL-only consumer path (no `icpx`); Debian patterned after `orb-extractor` / `liborb-lze`; optional OpenCV adapter.
3. **Do not** put ORB-SLAM3 or univloc types inside this library.

**Gate for consumers:** install `libsift-extractor-dev` on an OpenCL ICD machine before ORB/Collab SIFT link smoke.

## Phase 2 — ORB-SLAM3 sample: SIFT front-end (paper path) — **wiring done; link/EuRoC pending**

Repo: [src/pipelines/orb-slam3-sample](../../src/pipelines/orb-slam3-sample)

Work as **patches** on the submodule (series `patches/0001`–`0005` plus `intel-sift/patches/0006`), not a fork of upstream. **Prove the SIFT code path works; do not chase real-time or paper numbers here.**

| Item | State |
| --- | --- |
| `SIFTextractor` / `SIFTmatcher` + OpenCV adapter glue | Done (`intel-sift/`) |
| `Feature.type: ORB\|SIFT`, mono Tracking/Frame wiring, float `DescriptorDistance` | Done (`0006` patch) |
| FSIFT + provisional vocab train (CPU OpenCV) | Done (`FSIFT.*`, `train_sift_vocab.py`) — binary DBoW2 packaging still TBD at ICD bring-up |
| Host matcher unit test | Done (passes without ICD) |
| Place-recog BF expand / init-reloc yaml gates | Scaffolded; full EuRoC exercise needs ICD |
| `-DWITH_SIFT_EXTRACTOR=ON` link + EuRoC mono smoke | **Open (ICD)** |
| GPL + commercial-contact notice | Done (sample README) |

Apply: `cd src/pipelines/orb-slam3-sample && ./intel-sift/apply_sift_frontend.sh`

## Phase 3 — Collaborative SLAM: SIFT variant (product path) — **integration done; colcon pending**

Repo: [src/components/collaborative-slam](../../src/components/collaborative-slam)

Mirror `USE_GPU_LEVEL_ZERO` / `liborb-lze` patterns. **Integration correctness first.**

| Item | State |
| --- | --- |
| `USE_SIFT_EXTRACTOR` (mutex with Level Zero) + `sift_orb_compat` | Done |
| L2 distance remap in matchers | Done |
| `SiftDescriptor.msg` + `feature_type` on Keyframe/Landmark | Done |
| Tracker encode + server decode (keyframes); landmark encode/decode both ways | Done (`descriptor_codec.h`, Client/server/tracking paths) |
| Connect-time feature_type mismatch errors | Done |
| JSON map I/O for float128 descriptors | Done |
| `-sift` PROVIDES/CONFLICTS/REPLACES + slam `.links` | Done (humble/jazzy/lyrical) |
| Vocab path notes in `tracker.yaml` / README | Done (artifact trained offline; load at ICD bring-up) |
| `colcon` build + tracker/server `-sift` runtime smoke | **Open (ICD)** |
| Full reloc/merge BF verification parity with paper | Partial — finish during ICD bring-up / Phase 5 |

Launch remains the same as ORB; front-end is compile-time only (`-DUSE_SIFT_EXTRACTOR=ON`).

## Phase 4 — Docs and integration checklist (suite) — **done**

- Consumer READMEs: license callouts; Collab SIFT build flag; intel-sift README.
- Integration smoke checklist: [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md) (CPU boxes checked; ICD boxes open).
- No unverified endoscopy accuracy claims; paper cited as motivation only.
- User-guide Sphinx page for SIFT architecture is optional follow-on if maintainers want it under `/development-stack/`.

## Phase 5 — Target-HW tuning and optional hardening — **not started**

**Run after moving the code to the target platform (Intel Arc / product SKU).**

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
| 1 | sift-extractor SLAM-ready API + OpenCL deb | edge-ai-libraries | Integration | Sources done; ICD build open |
| 2 | ORB-SLAM3 SIFT patches + provisional vocab + smoke | robotics-ai-suite | Integration | Wiring/host done; link/EuRoC open |
| 3 | Collab-SLAM `-sift` variant + msgs | robotics-ai-suite | Integration | Wire/packaging done; colcon open |
| 4 | Docs, license messaging, smoke checklist | robotics-ai-suite (+ library README) | Integration | Done |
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
- **sift-extractor maturity** (static libs, thread model)—Phase 1 ICD install is the hard gate for link smoke, not for perf.
- **License confusion**—every ORB-SLAM3 SIFT doc must state GPL/commercial fee; Collab path is the shippable one.
- **False perf conclusions on this machine**—do not use early-phase timings to pick OpenCL vs SYCL or to gate merges.

## References

- Motivation paper: [CudaSIFT-SLAM (arXiv:2405.16932)](https://arxiv.org/abs/2405.16932)
- Primitive: `edge-ai-libraries/libraries/sift-extractor`
- ORB GPU packaging pattern: `edge-ai-libraries/libraries/robotics-ai-libraries/orb-extractor`
- Smoke checklist: [sift-slam-integration-smoke.md](sift-slam-integration-smoke.md)
