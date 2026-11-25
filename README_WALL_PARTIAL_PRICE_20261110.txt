Melati Developer Offline - Wall partial price fix (10 Nov 2026)

Observed log:
  selected=8, GOLD UNKNOWN (red=21.4%, white=0.0%), ELIXIR ACTIVE, ADD ACTIVE.

Before: RuntimeEngine::UpgradeMorePair::valid() demanded BOTH price states
readable, so a single UNKNOWN aborted the entire purchase loop.

Now:
1. Each price is validated independently. If both buttons have safe distinct
   positions and at least one price is readable, the loop may continue.
2. Clicking a resource requires a fresh same-frame read of THAT button as
   ACTIVE. UNKNOWN and RED buttons are never clicked.
3. Strong red text with merged characters is interpreted as RED even if it
   forms one connected component. Configured red thresholds are respected.
4. If both prices are UNKNOWN, button location is ambiguous, or all available
   resources are RED, the flow fails closed or reduces selected walls.
5. Regression fixture added for merged-red pricing. Existing Zoom MEmu native,
   Dashboard Wall Counter, Wall schedule, Builder check, and Add Wall checks
   remain unchanged.

Update: unzip source into D:\Melati COC, do not replace existing data/
folder, then run BUILD_DEVELOPER_OFFLINE.bat on Windows.

Static verification was performed in this environment. Windows Qt6/MEmu
compile and runtime validation were not available.
