MELATI - Wall Home Cleanup / Exit Game fix (2026-11-25)
Base: Melati_Dual_Instance_Single_Pass_OCR_20261125_FullSource.zip.

- Removed unconditional Android Back from the Wall failure handler, failed Wall
  preparation, and post-Wall resource check. Explicit Back actions in other
  user-configured flows and unrelated recovery paths are not changed.
- All Wall exits now converge on visual Home cleanup (unless STOP is requested).
  Before a second currency cycle, the same Home cleanup runs.
- Cleanup checks one fresh screenshot per attempt. A configured Exit Game Cancel
  or Close Popup visual match can be clicked; otherwise an Attack Button match
  completes the check. No guessed coordinates, Back, generic OK or Confirm click
  in cleanup. Maximum five screenshots and two matched close/cancel clicks;
  settle delay uses existing wall_wait clamped to 0.35–2 seconds.
- If Home cannot be recognized, stop this runtime safely before Find Enemy Flow,
  zoom, or another upgrade. Auto-restart is blocked from that unknown screen.
  The other runtime is not stopped. Visual recognition depends on configured
  templates; the Home anchor alone cannot prove absence of every unknown modal.
- Optional new visual role: exit_game_cancel / Exit Game Cancel Button in
  Tools > Visual Assets > System Visual Roles. Capture ONLY the Cancel button
  of the Exit game? dialog, never Okay. No asset is bundled or auto-assigned.
  Existing Close Popup and Attack Button assets continue to be used.
- Existing wall payment/counter logic, Single Pass OCR, enemy OCR skip, global
  Tools, lineup drag and drop, dual instance and dashboard theme are retained.

Validation: 13 portable source regression scripts and the visual smoke test
passed. Static tests verify control-flow wiring; they do not test actual UI
recognition or Android input. Qt6 SDK/MSVC/MEmu unavailable in this environment.
No Windows compilation or live emulator test performed.

Install: close Melati, extract over existing source, run
BUILD_DEVELOPER_OFFLINE.bat. No data directory included.
