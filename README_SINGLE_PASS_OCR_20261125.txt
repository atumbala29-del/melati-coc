MELATI - Single Pass Resource OCR (2026-11-25)
Base: Melati_Dual_Instance_Lineup_DragDrop_20261125_FullSource.zip.
Supersedes README_ADAPTIVE_RESOURCE_OCR_20261125's runtime OCR confirmation behavior.

Home and Enemy share the single-pass path with Tools diagnostics:
- Exactly one capture per scan and at most two Tesseract invocations (one per resource).
- No recapture, waiting, confidence cutoff, threshold-proximity checks or OCR voting.
- Preprocessing: 3x upscale, bright/neutral mask to suppress colored resource bars,
  local contrast mask if initial mask is nearly empty, dominant baseline selection,
  tight crop and white border. No fixed left-edge deletion of the first digit.
- Choose PSM 13 for wide labels, PSM 7 for narrow labels BEFORE recognition.
- Confidence is recorded for diagnostics, not used as an acceptance threshold.
- Blank/malformed OCR is not zero. Existing enemy safety limit 50,000,000 retained
  (application guard, not official CoC limit). Legitimate zero remains acceptable.
- Enemy errors still fall through to Next, Home errors skip the upgrade check.
- OCR paths isolated via QTemporaryDir; OMP_THREAD_LIMIT=1 remains in place.
- Diagnostic log [OCR SINGLE] includes mode, frame count, calls, elapsed ms,
  recognized digits, segmentation mode and confidence per resource.
- No changes to saved configuration, global Tools, or lineup drag-and-drop.

TESTS:
12 source integration scripts passed, C++ parser/PSM test passed, C++ lineup test
passed (91520 cases), visual rule smoke test passed. Optional Python OpenCV
algorithm equivalent + Tesseract + actual compiled C++ TSV parser: 2 real Home
crops and 6 synthetic numeric labels recognized correctly; not a native C++
preprocessing or live MEmu test. CMake could not find Qt6 SDK in this environment.
Windows build and runtime performance/accuracy still require local verification.

Installation: close Melati, extract source over existing directory, run
BUILD_DEVELOPER_OFFLINE.bat. No data directory included.
