MELATI v1.0.0 - WALL COUNTER FIX (Developer Offline)

ISSUE
- Dashboard Wall total could stay at 0 when the runtime sent a payment click but STOP
  arrived during the following delay, or when wall_upgrade_totals.json could not
  be written. Storage errors were previously silent.
- A delayed runtime signal could be ignored after the bot was marked STOPPED.

CHANGES
- Count selected Walls immediately after the payment button ADB click returns success.
  A later STOP / popup delay cannot discard this event; count is not added twice.
- Carry the original runtime profile name with the queued counter event.
- Update the Dashboard number immediately, even if saving to disk fails.
- Persist with a per-file lock and atomic QSaveFile commit, merging other profiles.
- Keep unsaved increments in memory and retry on a five-second timer.
- Write clear [WALL COUNTER] messages for queued increments and persistence results.
- Counter remains cumulative per profile and displays one integer, not x/y.
- Counting is based on payment clicks sent by Melati, NOT server-confirmed upgrades.
- Gold/Elixir detection, Add/Remove Wall, native MEmu zoom, optional worker check,
  Wall Upgrade More, farming and existing data are not modified.

HOW TO VERIFY
1. Back up and close Melati, overwrite source in D:\Melati COC.
2. Run BUILD_DEVELOPER_OFFLINE.bat.
3. Start bot using UPGRADE + FARM with Wall enabled.
4. After a successful payment click in Upgrade More, the log should show:
     [WALL COUNTER] Pembayaran dikirim: +N Wall (profil: TH 14).
     [WALL COUNTER] Tersimpan: +N Wall | Profil=TH 14 | Total=...
5. The Dashboard Wall number must increase immediately and remain after STOP/restart.
6. If saving fails, read the reason/path in [WALL COUNTER], fix filesystem permissions,
   and allow automatic retry. File: data/global/wall_upgrade_totals.json.

NOTES
- The counter will remain 0 if no payment click was successfully sent. Selecting
  Walls with Add Wall alone does not count them as upgraded.
- This patch does not include data/ so user configuration is not overwritten.
- Native Windows Qt6/MSVC compilation and actual MEmu tests are NOT done here.
- Portable static regressions: python tests/test_wall_counter_wiring.py,
  python tests/test_upgrade_more_only.py. Qt GUI tests: automation_tests.cpp.
