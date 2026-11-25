MELATI Developer Offline - Wall Upgrade More Only
Date: 2026-11-11

CHANGES
- The separate Single Wall (one-by-one) engine has been removed from RuntimeEngine.
- Any enabled Wall upgrade now always runs Upgrade More.
- Removed the "Upgrade Multiple Walls" toggle from Dashboard; Wall under Automatic Upgrades is the only switch.
- Existing profiles with legacy upgrade_more_wall=false or missing this key are safely migrated: it is ignored on load and removed when dashboard is saved.
- Removed the unused "Consecutive wall upgrades" Timing setting; old values are discarded during automation config normalization.
- Wall cycle limit is shown as 1-2 (runtime already imposed a hard limit of 2).
- Add Wall, Remove Wall, Gold/Elixir detection and Worker optional check remain unchanged.
- data/ is excluded from the patch so profiles and asset templates are not overwritten.

INSTALL
1. Exit Melati.
2. Back up D:\Melati COC and current data folder.
3. Extract the archive over D:\Melati COC.
4. Run BUILD_DEVELOPER_OFFLINE.bat.

STATUS
Static source integrity and migration checks are provided. Windows Qt6/MSVC build and live MEmu behavior require validation on the user's machine.
