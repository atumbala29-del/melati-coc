MELATI - Enemy OCR Next / Search Navigation Fix
Base: Melati_Dual_Instance_Adaptive_OCR_20261125_FullSource.zip

Enemy: a failed adaptive OCR scan now falls through to the same vision-based
Next action and configured next_wait as an ordinary low-loot enemy. No outer
retry of the same OCR scan, no blind ADB BACK, and no attack with unknown loot.
Enemy adaptive fallback uses at most 2 frames (Home remains 3); confident
normal path still uses one screenshot and two Tesseract calls. Values above
50,000,000 per enemy resource are rejected before voting and again after voting.
This is a deliberately generous defensive application limit, not an official
CoC limit; future changes in loot limits may require adjustment.

Next: existing vision detection retries remain, and successful detection must
also have a successful ADB tap command. If Next fails, check Home and known
recovery markers. After a known recovery, retry Next once using vision retries.
If neither Next nor Home is confirmed, stop safely and prevent auto-restart from
an unknown search screen. Any RestartHome result waits for the Attack anchor.
Home Wall OCR requires the Attack anchor; failed Home OCR skips the Wall upgrade.
Existing equal-valid-loot stuck detection remains unchanged. No changes to
OCR region geometry or preprocessing; a bad region can still cause scan errors.

No settings change needed; global Tools, dual instance, assets, profiles and
layout remain unchanged. Extract over source, run BUILD_DEVELOPER_OFFLINE.bat.
No data folder included.

Validation: 11 Python source integration checks, portable C++17 resource
consensus tests including the reported extreme values, portable visual smoke
check, ZIP integrity and SHA256 manifest. Full CMake configure attempted but
Qt6 SDK unavailable; Windows/MSVC and live MEmu/CoC testing not performed.
