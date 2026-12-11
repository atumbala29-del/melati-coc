# UI asset manifest
All runtime assets live in src/resources/themes/teal_gold and are isolated from user computer-vision templates under data.
- branding/mark.png: cropped from generated MELATI brand lockup; 56×64 indexed transparent PNG.
- backgrounds/castle.png: cropped from generated castle illustration; 156×73 indexed transparent PNG.
- dashboard/townhall.png: cropped from generated automation icon sheet; 67×72 indexed transparent PNG.
- icons/atlas.png: 384×192, 32 independently addressable 48×48 line glyphs. Alpha mask tinted by TealGold::icon. Atlas source icons/*.svg use the same paths.
- tokens.json: reference dimensions, spacing, colors, typography and index map.
- src/themes/TealGold.qss: scoped stylesheet; src/themes/TealGold.h: native reusable widgets, cached icon helper and toggle.
- Original high-resolution generated sheets are not included; the three optimized crops and vector equivalents are the chosen runtime assets. No rasterized text. The illustrated crops are deliberately small for compact desktop use; higher DPI versions can be prepared later if screenshot comparison requires them.
Resource prefix: :/themes/teal_gold/. Original :/ui resources remain intact. Current application does not load or activate these assets yet. No new dependencies or compilation was performed.
