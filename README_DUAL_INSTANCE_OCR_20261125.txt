MELATI - Dual Instance / Verified Resource OCR (2026-11-25)
Base: Melati_Tools_Global_All_Profiles_20261123_FullSource.zip

INSTALL
Close all existing Melati processes. Backup the project and data folder. Extract
this full source over the existing project and run BUILD_DEVELOPER_OFFLINE.bat.
No data directory is included. Existing profiles/global Tools are not migrated or reset.

DUAL INSTANCE
1. Open both MEmu emulators manually. In Melati, configure and save two different
   profiles in Settings with distinct actual ADB ports, resolutions and Lineups.
   Common MEmu ports are 21503 and 21513, but verify the real ports.
2. Load the primary profile normally. Select the Instances tab (Ctrl+6).
3. Select the saved second profile. START/STOP each independently, or START ALL
   (second start queued for 1500 ms) / STOP ALL (also cancels queued start).
4. Primary log is in Log; secondary log is in Instances. Cards show session counters,
   status and Windows whole-PC CPU/RAM. Global Tools and profile/lineup editing
   are disabled while any runtime is active; stop both before editing.
   Settings and Lineup of the second profile must be configured before starting.
   This release does not start emulator processes or discover/assign ADB ports automatically.
   Do not run other Melati processes against either of these same devices.
5. Wall totals retain per-profile persistence. Session attack counts indicate battle starts;
   wall counts indicate payment commands sent, not independently verified server-side upgrades.
   Windows Ctrl+Wheel operations are serialized within this process. Native/custom
   MEmu zoom requires the existing standard 21503 + 10*index port mapping; nonstandard
   mappings now skip zoom rather than guessing a running VM. Use MEmu native when possible.

OCR
- Home and Enemy each use the same function for manual tests and runtime. Existing
  Home/Enemy preprocessing variants are retained, but both resources are cropped
  from one fresh screenshot per attempt. The screenshot must match the saved resolution.
- PSM 8/13/7 majority voting; a single candidate is not accepted without two votes.
  Reject malformed/multiline values, empty results, or >9 digits; valid zero is distinct.
- Require identical valid Gold AND Elixir readings on two consecutive frames,
  maximum 3 frames per read. An inconsistent result never triggers upgrade/attack.
- Enemy OCR errors retry without clicking Next. Two failed reads invoke recovery;
  unchanged prior loot also waits before sending another Next command.
- Isolated temporary PNGs via QTemporaryDir, checked writes, Tesseract OMP_THREAD_LIMIT=1.
  Runtime logs [OCR VERIFIED] with port, raw Gold/Elixir and frame history; failed
  reads log diagnostic reason. STOP is checked between OCR attempts and during Tesseract waits.
- Tools > Resolution Setup > Diagnostics: TES OCR HOME and TES OCR ENEMY (enter the
  corresponding screen manually before testing). Debug crops/processed PNGs are
  saved as debug_home_<port>_* and debug_enemy_<port>_* in the project root.
- Two stable but identical misrecognitions can still pass; test actual screenshots.
  Extra screenshot/OCR work can increase scan time, especially on slow PCs.

VALIDATION
10 portable static source checks, portable C++ ResourceConsensus test compiled
with GNU C++20 -Wall -Wextra -Werror, and portable visual smoke test passed.
CMake configuration attempted but blocked at find_package(Qt6) (Qt6 SDK unavailable).
No full Qt/MSVC compilation or live dual-emulator, OCR image, Windows input test.
Test both emulators individually before START ALL; verify ports and OCR values.
