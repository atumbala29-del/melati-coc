MELATI - CUSTOM PINCH (experimental) - 2026-11-26
=================================================
Base: Resource Efficiency / Single Pass OCR / Dual Instance.
No build performed; use BUILD_DEVELOPER_OFFLINE.bat locally.

1. Stop both Melati runtimes. Open CoC Home on the target emulator.
2. Tools > Automation > Zoom Out > Custom Pinch (2 jari, eksperimental).
3. Capture CoC & pilih 4 titik pinch. Click A start, A end, B start, B end.
   Example on a clear horizontal line: (18%,50%), (42%,50%), (82%,50%), (58%,50%).
   Right-click undoes the last point. SAVE POINTS accepts them. Points must move inward,
   not cross or meet. Choose empty ground, not buttons.
4. Set Jumlah zoom otomatis, Zoom pinch: durasi (ms), pause and settle delay.
   Try 1-3 repeats, 500 ms, 150 ms pause, 350 ms settle initially.
   The duration is approximate: Android sendevent process overhead adds time.
   Rotation mapping 0/1/2/3 means 0/90/180/270 degree coordinate transform.
   Leave 0 first; test on the exact emulator display orientation. The app cannot
   infer the correct touch axis orientation or prove the camera actually zoomed.
5. Tes zoom 1 langkah. Confirm the map really zooms out without moving to a menu.
6. Save global Tools only after the test works. Check the second emulator too,
   especially if its orientation/virtual touchscreen differs.

Backend: getevent -lp discovers exactly one direct multitouch Protocol B device
with at least two slots and tracking IDs. The Android shell must already be able
to write that input node. No root activation, su invocation, chmod, external
helper, Windows mouse injection or independent input swipe. Unsupported or
ambiguous devices are rejected. Native MEmu remains the default and can be
selected manually at any time; no automatic fallback after partial pinch.
Each move updates both slots before a common SYN_REPORT; both slots are released
at completion, with best-effort release on error. STOP is checked between gestures.
Automatic zoom uses the global repeat count; explicit ZOOM_OUT steps retain
their own repeat override. UI test sends one gesture only.
The ADB target serial is explicit; custom pinch does not use the Windows cursor.
If the test fails for permission or capabilities, use MEmu Native / Ctrl+Wheel.
No actual MEmu test or Windows compilation has been performed.

References:
https://docs.kernel.org/input/multi-touch-protocol.html
https://source.android.com/docs/core/interaction/input/getevent
