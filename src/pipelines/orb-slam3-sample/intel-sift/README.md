# Intel SIFT front-end for ORB-SLAM3

Functional integration scaffold for edge-ai-libraries `libraries/sift-extractor`
(Apache-2.0). The ORB-SLAM3 tree remains **GPLv3**; closed-source commercial
use still requires a Zaragoza commercial license.

## What is included (Phases 0–4)

| Piece | Status |
| --- | --- |
| `SIFTextractor` | Extract + mask + octave mapping via sift_extractor |
| `SIFTmatcher` | Float128 BF + Lowe ratio (+ mutual) |
| CMake `WITH_SIFT_EXTRACTOR` | Via `apply_sift_frontend.sh` |
| Tracking / Frame / ORBmatcher / DBoW2 SIFT vocab | **Not fully rewired yet** — next integration step before target-HW tuning |

## Apply into ORB_SLAM3

```bash
cd src/pipelines/orb-slam3-sample
# ensure ORB_SLAM3 sources exist
./intel-sift/apply_sift_frontend.sh
```

Build ORB_SLAM3 with:

```bash
cmake -S ORB_SLAM3 -B ORB_SLAM3/build -DWITH_SIFT_EXTRACTOR=ON ...
```

Requires `libsift-extractor-dev` (OpenCL-primary package; no `icpx`).

## Remaining functional work (still pre-HW-tuning)

1. Settings / yaml `Feature.type: ORB|SIFT` and construct `SIFTextractor` in `Tracking`.
2. Frame / matcher paths that assume CV_8U Hamming → float L2 / `SIFTmatcher`.
3. Train provisional `SIFTvoc` for DBoW2 candidate retrieval; BF verify for merge/reloc.
4. Smoke on EuRoC mono (correctness only).

These need a machine with `libsift-extractor-dev` (OpenCL headers/ICD). They do **not** require Arc performance tuning.

Performance / threshold / vocab bake → Phase 5 on target Arc HW.
