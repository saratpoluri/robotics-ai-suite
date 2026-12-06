# create_sift_dbow2_vocab

Provisional **float SIFT** DBoW2 binary vocabulary trainer for Collaborative SLAM
`USE_SIFT_EXTRACTOR` builds.

## Why this exists

Collab loads BoW via `bow_vocabulary::loadFromBinaryFile` (`USE_DBOW2`). With
`USE_SIFT_FEATURES`, `bow_vocabulary` is
`DBoW2::TemplatedVocabulary<FSIFT::TDescriptor, FSIFT>` (not FORB). The Python
`train_sift_vocab.py` leaf-center text dump is **not** loadable by Collab; this
tool writes a real `.dbow2`.

## Build (arc)

```bash
export DBOW2_PREFIX="${HOME}/work/install/dbow2"
# OpenCV via system or ~/work/sysroot pkg-config as needed
cd /path/to/collaborative-slam/tools/create_sift_dbow2_vocab
./compile.sh
```

## Train

```bash
mkdir -p ~/work/vocab
./build/create_sift_dbow2_vocab \
  --images /path/to/images \
  --out ~/work/vocab/sift_vocab.dbow2 \
  --k 10 --levels 3 --max-features 800 --max-images 80
```

Point tracker/server `vocabulary:=/home/labrat/work/vocab/sift_vocab.dbow2`
(see `config/tracker_sift.yaml`). Quality retune is Phase 5.
