MELATI v1.0.0 / DEVELOPER OFFLINE — DASHBOARD 2.0
11 November 2026

SCOPE
Only the Dashboard layout and its UI state behavior were updated. RuntimeEngine,
Upgrade More, Gold/Elixir detection, profile JSON structure, attack modes and the
existing wall counter persistence were not changed.

WHAT CHANGED
- New compact, scrollable light-theme Dashboard with a status header, profile/ADB/
  emulator resolution row, four separate metrics (duration, attacks, cumulative
  wall count and recovery), and distinct Start/Stop/Attack actions.
- Mode selection is now clearly separated from upgrade target selection:
    Farm + Auto Upgrade -> shows Wall, Building, Hero, Troops choices
    Farm Only           -> hides upgrade choices but preserves their saved values
    Rank Battle         -> shows After Rank selection; targets are visible only if
                           the selected continuation is Farm + Auto Upgrade
- The Wall toggle directly enables Upgrade More. No Single Wall option is restored.
- An inline status warns when no upgrade targets are enabled.
- Spell Drop, Event after Home, Battle Popup, and Remember Window Position are
  retained in the collapsible Advanced Settings panel.
- Operation mode, after-Rank choices, upgrade target toggles, spell placement and
  Event after Home settings are locked while the bot is running; Stop remains
  usable. Battle Popup and Remember Window remain independently configurable.
- Existing custom flow launch shortcuts remain available below the main controls.
- Developer Offline status is reduced to a small footer strip.
- Indonesian/English labels supplied for the new UI.

DATA COMPATIBILITY
- Existing values: UPGRADE + FARM, FARM ONLY, RANK.
- Existing profile keys and folder structure unchanged.
- Wall counter is the cumulative per-profile count of upgrade payment clicks sent;
  it is NOT a server-confirmed wall-upgrade count.
- No data/ directory is included in this ZIP.

INSTALL
1. Stop Melati and back up D:\Melati COC.
2. Extract the FULL SOURCE archive into D:\Melati COC and overwrite source files.
3. Run BUILD_DEVELOPER_OFFLINE.bat on Windows.
4. Open Dashboard, verify mode selection, target visibility and advanced panel.
5. Confirm runtime still launches and the Wall Counter updates after a payment.

VALIDATION
- Passed portable static regressions:
  python tests/test_dashboard_v2.py
  python tests/test_upgrade_more_only.py
  python tests/test_wall_counter_wiring.py
  python test_visual_rules.py
- Native Qt GUI regression cases were added to tests/automation_tests.cpp, but Qt6
  and MEmu are NOT available in this build environment. Windows compilation and
  emulator-based UI testing are not claimed.
