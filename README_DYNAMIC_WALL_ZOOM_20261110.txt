MELATI DEVELOPER OFFLINE - Dynamic Wall / Zoom / Dashboard
Patch date: 2026-11-10

SOURCE: Full source based on Melati_Worker_Check_Fix_20261110_FullSource.zip.
EXCLUDED: data/ and existing user profiles. Never overwrite data/ from a patch.

1) Check resources every N ATTACK
   Tools -> Automation -> Timing -> Cek Gold/Elixir tiap N attack.
   Default 1 (prior behavior). Set 5 to check immediately at start and
   then after 5 completed battles, then 10, 15, and so on.
   Search retries and failed battles do not increment the completed-battle count.
   Failed Home OCR remains retryable at the next valid Home opportunity.
   Setting saves to per-profile automation data. Start a new session to apply.

2) Upgrade More resource budget per Home check
   At most ONE successful payment-click per resource: Gold once and Elixir once.
   If both were available, it may open Builder a second time ONLY for the unused
   currency. It never reselects the spent currency in the same Home check.
   If the remaining currency is red/unreadable/unavailable, stop the Wall routine
   and proceed to Find Enemy flow. Existing fail-closed checks stay in place.

3) Wall count on Dashboard
   Wall  Session / Total profile  (example: 5 / 318).
   Open Upgrade More = 1 selected Wall; Add Wall = +1; Remove Wall = -1.
   Counters are committed only after a valid resource payment tap is sent.
   No count is recorded for aborted/cancelled selection loops.
   The UI metric counts the selected Walls submitted by the automation, not
   verified success from Clash of Clans servers. It is reset per session but
   cumulative per-profile totals persist in data/global/wall_upgrade_totals.json
   (actual path obtained from AssetLibrary::globalPath).

4) Zoom Out
   Tools -> Automation -> Zoom Out (dedicated tab):
     - Auto zoom toggle, number of steps, delay, settle time.
     - MEmu native (default): stable command, center controlled by emulator;
       its official memuc zoomout command has no X/Y parameters.
     - ADB PINCH: EXPERIMENTAL custom center X/Y, initial/final radius, duration;
       choose center by clicking a captured screenshot with pinch start/end preview.
       Capture tool: Capture layar CoC & pilih titik Zoom.
       Reset Zoom default restores MEmu native and standard values.
       Uses two parallel
       shell-input swipes. Some emulators serialize them and therefore cannot
       create a genuine multitouch pinch. Do not switch production to this
       method without testing in MEmu first.
   All changed fields are stored per profile. Both Home and Battle ZOOM_OUT
   consult zoom_method (where applicable).

5) Build
   Extract overwrite at D:\Melati COC (back up first).
   Run BUILD_DEVELOPER_OFFLINE.bat.

TEST STATUS:
   - Static source assertions passed.
   - Qt6/C++ build and emulator integration NOT run in this Linux environment
     because Qt6 and Windows MEmu are unavailable.
   - tests/automation_tests.cpp contains regression cases for count/interval,
     UI save, and configured pinch command generation for Windows Qt build.

MIGRATION: Existing profiles retain default native MEmu Zoom (safe) and wall
checks every attack until you explicitly change the new settings.
