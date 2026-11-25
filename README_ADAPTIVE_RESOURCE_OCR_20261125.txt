MELATI - Adaptive Resource OCR (Home + Enemy)
Base: Melati_Dual_Instance_Verified_OCR_20261125_FullSource.zip

No new configuration required. Tools, profiles, lineup, dual runtime and visual layout are unchanged.

Fast path: one screenshot; crop both regions from that screenshot before BGR conversion;
PSM 7 with TSV confidence (one Tesseract process per region, two total).
Both results must have valid digits, confidence >=92, no leading zeros, value >=100,
and be outside the configured threshold guard band (5%, minimum 10,000).
Confidence is Tesseract's word score, not a calibrated accuracy probability.

Fallback: uncertain fields reuse the first reading and vote with PSM 8/13.
If the fast path is not eligible, two consecutive matching valid pairs are required,
within three frames. An invalid frame resets consensus. Zero is not a failed read.
Failed reads retain the existing error/recovery flow, not a fabricated zero value.
Tesseract TSV uses -c tessedit_create_tsv=1 (no external TSV config file required).
Temporary directories stay isolated per scan; OMP_THREAD_LIMIT=1 per process.

Log: [OCR ADAPTIVE] home/enemy ADB=<port> mode=FAST/CONFIRMED frames=N tess=N elapsed=Nms
Includes primary raw digits/confidence and fallback readings. FAILED appears in the error log.
Tools > Resolution Setup > Diagnostics: TES OCR HOME / TES OCR ENEMY use the same pipeline.

Validation: 10 Python source checks, C++17 portable parser/threshold/consensus tests,
real Tesseract TSV output on synthetic numeric samples, portable visual smoke test.
On 7 synthetic samples, PSM7 correctly read all 7 with confidence 96.2-96.6;
PSM8 correctly read all 7 with confidence 33.1-76.2. Synthetic samples do not
establish live CoC accuracy or the fast-path hit rate. Windows/MSVC, Qt/OpenCV integration,
and actual dual-emulator speed not validated in this environment.

Extract over source and run BUILD_DEVELOPER_OFFLINE.bat. No data directory included.
