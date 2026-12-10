MELATI - BATTLE POPUP PERFORMANCE FIX - 2026-12-11
Base: Custom Pinch / Resource Efficiency / Dual Instance / Single Pass OCR.

Tools > Automation > Timing > Battle Popup: interval scan (s)
Default: 2.0 seconds, range 0.5-10.0 seconds, shared by all profiles.
Each runtime has its own monotonic scan clock and cooldowns.
Existing Battle Popup enable/disable and watcher assets are unchanged.
No additional thread, no repeated screenshot per deployment checkpoint.
A normal scan is eligible after the configured interval from the previous
scan's completion. Chained popups can be checked immediately after an actual
click and its existing configured after-click wait; guard remains 10 actions.
Disabled watchers, missing roles, and watchers still in cooldown do not trigger
unnecessary captures. Detection uses a fresh frame, not stale coordinates.
Battle wait uses real elapsed time, including scan duration, so the same delay
is not added again. A slow individual scan can still exceed a short wait.
Legacy Massive Wave timing, troop/hero/spell flow and OCR are unchanged.
For slower PCs, try interval 3.0-5.0 s; longer intervals mean slower detection.
No Windows build or live MEmu test performed. Local build only.
Extract over existing source and run BUILD_DEVELOPER_OFFLINE.bat locally.
Folder data is not included.
