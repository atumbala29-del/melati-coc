Worker counter regression fixture - 2 November 2026

worker_5of5.png: 56x26 pixel crop of the reported screenshot, containing only
its 5/5 worker counter and a small adjacent icon fragment. No player/profile
name or full screenshot is included. Used to regress the confidence failure
with actual outlined game digits. Scaled/padded versions are test inputs,
not additional live frames. Other count/zero cases use synthetic Qt text.

Upgrade price regression fixtures - 10 November 2026
upgrade_gold.png and upgrade_elixir.png: 105x105 controls cropped from the
reported game screenshot. No account name, resources balance, or whole village
is included. Tests recolor only price digits and composite these buttons into
new positions/sizes to exercise real template matching and relative crop logic.
These are deterministic same-frame fixtures, not live emulator evidence.

Add Wall label fixtures - 10 November 2026
add_wall_red.png: exact 115x115 crop from user screenshot showing RED Add Wall.
add_wall_white.png: same button with label-red pixels recolored white;
used to test the stored WHITE template matching a live RED state.

Upgrade runtime mixed-currency screenshots - 11 November 2026
real_gold_active.png, real_elixir_active.png, real_elixir_red.png:
117x117 / 118x119 button-only crops from user-supplied screenshots.
No account information or village view is retained. The red Elixir crop
was shown alongside ACTIVE Gold. Used to prevent mistaking beige/gold
button artwork for a resource icon and dropping RED Elixir as NOT_FOUND.

resource_home_gold_19000000.png / resource_home_elixir_18931000.png:
Cropped Home resource digits from the existing wall-price screenshot, used for
single-pass OCR smoke tests. No full screenshot included.
