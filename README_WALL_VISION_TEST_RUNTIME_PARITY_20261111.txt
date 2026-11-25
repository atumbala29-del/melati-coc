MELATI Developer Offline - Wall Price Vision: TEST/Runtime Parity
Date: 2026-11-11
Base: Melati_Optional_Worker_Check_20261111_FullSource.zip

Issue
- TEST on Upgrade with Elixir (active) reported a strong asset match
  (e.g. score 0.9823), but Upgrade More runtime reported ELIXIR NOT_FOUND.
- TEST only validated the template; runtime additionally required a fixed
  HSV icon-color/blob threshold that could reject a genuinely found button.

Changes
1. VisionEngine::detectUpgradeMoreResourceState now records reasons for
   strict icon rejection and accepts an optional diagnostic QString pointer.
2. If strict detection has no confirmed button, the engine attempts the SAME
   color-sensitive asset matcher used by TEST, with an extra high-confidence
   threshold (>=0.85) and a resource-specific hue check on the live frame.
3. Recovery never skips checking the Gold/Elixir icon, the current price
   color, the button position, or Gold/Elixir rectangle overlap.
4. Gold icon recovery uses saturation >=85 to avoid beige backgrounds;
   Elixir uses hue 122..178 with saturation >=35 to include softened purple.
5. Tools > Visual Assets > TEST (for Gold/Elixir) now performs BOTH the
   ordinary template check and the actual runtime state check on ONE frame.
   It explicitly reports runtime FOUND/NOT_FOUND and ACTIVE/RED/UNKNOWN.
6. Runtime logs a compact [WALL VISION] explanation when fallback was used
   or if detection failed, including rejected color/shape counters.
7. C++ regression fixture for desaturated purple Elixir and failure-closed
   behavior was added to tests/automation_tests.cpp.

Compatibility
- The optional CHECK_WORKER toggle, MEmu Native zoom, Wall Counter, dynamic
  Home resource checks, and Add Wall/Remove Wall flow were retained.
- No data/ files included. Existing user profiles/assets stay unchanged.

Safety
- Asset TEST success alone does NOT authorize a payment. The fallback
  additionally validates currency hue, current price state and position.
- UNKNOWN prices cannot trigger a payment.
- Buttons for different currencies must have different non-overlapping
  rectangles, as in the existing runtime validation.

Install
1. Stop Melati and make a backup of D:\Melati COC.
2. Extract full source ZIP over D:\Melati COC.
3. Run BUILD_DEVELOPER_OFFLINE.bat on Windows with the existing toolchain.
4. Open CoC's Upgrade More screen; TEST Gold and Elixir from Visual Assets.
5. Check 'Runtime tombol' and 'Harga' in the result popup.

Validation limits
- Static source checks and OpenCV image fixture computations were performed.
- Native Windows / Qt6 build and MEmu runtime were NOT available here.
- The failing user's wall_price_20261111_062246_317.png was not provided,
  so the live frame that failed has not been reproduced directly.
