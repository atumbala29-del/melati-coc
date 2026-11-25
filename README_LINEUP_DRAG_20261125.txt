MELATI - LINEUP DRAG & DROP - 2026-11-25
Based on Dual Instance Enemy OCR Next Fix.

Usage:
- Stop both runtimes (the existing edit lock is retained).
- Open Lineup, hold the dotted row number and drag it to a new position.
- A gold insertion line marks the destination; move near the top/bottom edge
  to scroll long lists. Release the mouse to commit the move.
- Dropping at the same position or cancelling the drag does not change order.
- Up/down buttons remain available. Asset, quantity, hero skill and spell
  delay move together; the existing profile save path persists the new order.
- Lineup remains per profile. Global Tools are unchanged. The runtime's
  existing deployment modes still control how the ordered lineup is used.

Verification: 12 portable source regression scripts, 91,520 C++ insertion
combinations, C++ resource consensus tests and visual fixture smoke test passed.
Native Windows Qt GUI drag behavior and full EXE compilation have not been
verified in this environment (Qt6 SDK unavailable).
