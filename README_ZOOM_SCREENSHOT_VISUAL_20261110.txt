MELATI Developer Offline - Zoom Out from Live Clash of Clans Screenshot
2026-11-10

WHAT CHANGED
- New dedicated Tools -> Automation -> Zoom Out tab. The previous zoom fields
  have been relocated from Timing; existing settings remain compatible.
- Button: Capture layar CoC & pilih titik Zoom.
  Takes an ADB screenshot of the selected/connected CoC emulator and opens a
  full-size visual selection dialog. Click the CoC screen to choose the center.
  Green crosshair = center; yellow points = starting touch positions;
  blue points = ending touch positions.
- Edit X/Y and start/end radii directly while previewing the screenshot.
- Ambil ulang layar CoC recaptures without leaving the dialog.
- Invalid pinch coordinates (outside screen / reversed radius) cannot be saved.
- Gunakan titik zoom applies X/Y and radii and saves to the active profile.
  It automatically selects experimental ADB_PINCH and enables auto zoom.
- Reset Zoom default restores auto zoom ON, method MEMU, number of steps 6,
  center X/Y 50/50, start/end radius 30/8, duration 500ms,
  step delay 80ms, settle delay 350ms, and saves to the profile.

IMPORTANT
The built-in MEmu native zoomout command does NOT support center coordinates.
Custom positions require ADB pinch, which consists of parallel shell-input
swipes. Some emulator builds serialize these commands instead of performing
true multitouch. Test in MEmu before relying on custom pinch.

INSTALL
- Back up the current D:\Melati COC source folder.
- Extract this ZIP with overwrite into D:\Melati COC.
- Run BUILD_DEVELOPER_OFFLINE.bat.
- Your data/ folder is not included in the ZIP and will not be overwritten.

VALIDATION
- Source-level integration assertions passed.
- Added native Qt regression tests for picker click, invalid edge selection,
  per-profile persistence and reset; they require Qt6/Windows to run.
- Windows compile/MEmu execution not run in this Linux workspace: Qt6 and
  the MEmu emulator are not installed here.
