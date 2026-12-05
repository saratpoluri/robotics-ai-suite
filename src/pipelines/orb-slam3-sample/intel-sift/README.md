# Intel SIFT front-end for ORB-SLAM3

Functional integration for edge-ai-libraries `libraries/sift-extractor`
(Apache-2.0). The ORB-SLAM3 tree remains **GPLv3**; closed-source commercial
use still requires a Zaragoza commercial license.

## Layout

| Path | Purpose |
| --- | --- |
| `include/SIFTextractor.h`, `src/SIFTextractor.cc` | GPU/OpenCL extract via sift_extractor |
| `include/SIFTmatcher.h`, `src/SIFTmatcher.cc` | Float128 BF + Lowe (+ mutual) |
| `include/SIFTVocabulary.h`, `Thirdparty/.../FSIFT.*` | Provisional DBoW2 SIFT vocab types |
| `scripts/train_sift_vocab.py` | CPU OpenCV SIFT → leaf centers (no ICD) |
| `config/EuRoC_SIFT_example.yaml` | `Feature.type: SIFT` keys |
| `patches/0006-intel-sift-frontend-wiring.patch` | Frame/Tracking/ORBmatcher + CMake |
| `tests/test_sift_matcher_host.cpp` | Host-only matcher smoke |
| `apply_sift_frontend.sh` | Copy/apply into `ORB_SLAM3/` |

## Apply into ORB_SLAM3

```bash
cd src/pipelines/orb-slam3-sample
./intel-sift/apply_sift_frontend.sh
```

Build with `-DWITH_SIFT_EXTRACTOR=ON` after `libsift-extractor-dev` (OpenCL package; no `icpx`).

Yaml (merge into a real EuRoC config):

```yaml
Feature.type: "SIFT"
Feature.siftBackend: "opencl"
```

## What works without OpenCL / Arc

- Host `SIFTmatcher` unit test
- `train_sift_vocab.py` (OpenCV CPU SIFT)
- Source wiring: mono Frame/Tracking `Feature.type`, float `DescriptorDistance`

## Needs OpenCL ICD (not Arc)

- Link/run `SIFTextractor` against sift_extractor
- EuRoC correctness smoke

## Needs target Arc (Phase 5)

- Timing, threshold/vocab bake, real-time claims
