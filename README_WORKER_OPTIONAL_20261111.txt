MELATI v1.0.0 - OPTIONAL WORKER CHECK - 2026-11-11

Location: Tools > Automation > Workers > Check Worker before Upgrade.
Profile-scoped option. Default is ON for existing profiles.

ON: CHECK_WORKER reads Builder (Wall/Building/Hero) or Research (Troops) and blocks the upgrade when unavailable/unreadable.
OFF: CHECK_WORKER step remains structurally present but is explicitly skipped by the runtime. No OCR/indicator selection is required for that step. Other upgrade validations (target, upgrade confirmation, Wall payment) are unchanged. An attempt may fail if no Builder/Research worker is actually available.

Apply: extract full-source ZIP into D:\Melati COC, then run BUILD_DEVELOPER_OFFLINE.bat. The ZIP omits the data folder to preserve local profiles.

Verification: Source checks and test assertions are bundled. Windows Qt/MEmu runtime verification must be done on the user's machine.
