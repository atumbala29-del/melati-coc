"""Validate Theme.h resource chunking (run: python tests/test_theme_color_only_msvc.py)."""
from pathlib import Path
import re
source = (Path(__file__).resolve().parents[1] / "src" / "Theme.h").read_text(encoding="utf-8")
parts = re.findall(r'QString::fromUtf8\(R"QSS\((.*?)\)QSS"\)', source, re.S)
assert len(parts) >= 2, "Theme stylesheet must be split into independent QString expressions"
assert all(len(part.encode("utf-8")) < 4000 for part in parts)
assert source.count('inline const QString modernStyle =') == 1
assert source.count('inline const QString appStyle=modernStyle;') == 1
assert source.count('inline QString styleFor(bool) {return modernStyle;}') == 1
assert 'QPushButton#DashboardModeUpgradeFarm' in ''.join(parts)
print(f"PASS: {len(parts)} chunks, stylesheet {sum(len(s.encode('utf-8')) for s in parts)} UTF-8 bytes")
