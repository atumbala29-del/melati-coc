Melati Developer Offline - Wall resource intermittent miss fix
Date: 2026-11-11
Base: Melati_Wall_Vision_Runtime_TEST_Parity_Fix_20261111_FullSource.zip

Issue
- After adding walls, Elixir price turns red but the currency icon is still
  visible. Gold may remain ACTIVE.
- The old Elixir detector rejected a valid purple droplet because the beige
  button frame had more yellow pixels than the purple icon.
- The old payment gate also required BOTH currency buttons to be detected,
  even when one verified ACTIVE currency was enough.

Changes
1) VisionEngine.cpp: The purple droplet is checked for its own connected
   component and intensity. Beige/yellow UI trim is no longer interpreted as
   contradictory evidence for the Elixir icon.
2) VisionEngine.cpp: Currency-aware fallback follows the same correction;
   Gold still rejects substantial purple droplet evidence.
3) RuntimeEngine.cpp: One verified ACTIVE payment button can proceed while
   the OTHER is RED, UNKNOWN, or NOT_FOUND. Both detected rectangles must
   remain non-overlapping. UNKNOWN/RED are NEVER clicked.
4) RuntimeEngine.cpp: If Add Wall is temporarily unreadable, stop adding and
   revalidate the selected Wall payment rather than discarding a safe choice.
5) tests/fixtures: Small, button-only screenshots from the user, excluding
   player identifiers, cover the beige/purple conflict and red cost text.
6) tests/automation_tests.cpp: Adds a regression with live-sized crops,
   cross-resource identity, current price, and separated click rectangles.
7) test_visual_rules.py: Cross-platform OpenCV smoke check for color ratios
   and a masked white-to-red asset match.

Compatibility
- Keeps Optional Worker Check, MEmu Native Zoom, Wall Counter, interval
  Home resource checks, and Add/Remove Wall flows.
- Includes complete source and excludes data/ to preserve user profiles.

Validation
- Portable OpenCV test passes against screenshot-derived button crops.
- C++/Qt compilation and MEmu runtime behavior not validated in this
  environment: requires Windows with installed Qt/OpenCV/MEmu.
