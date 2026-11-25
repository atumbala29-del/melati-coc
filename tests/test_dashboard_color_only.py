"""Portable invariants for Midnight Gold color-only update."""
from pathlib import Path
from hashlib import sha256
root=Path(__file__).resolve().parents[1]
main=(root/'src/MainWindow.cpp').read_text(encoding='utf-8')
# Dual Instance intentionally adds a sixth navigation item; keep the compact shell.
assert 'resize(740, 520)' in main and 'setMinimumSize(720, 520)' in main
assert '"Dashboard","Pengaturan","Lineup","Tools","Log","Instances"' in main
assert 'bar->setFixedHeight(34)' in main
style=(root/'src/Theme.h').read_text(encoding='utf-8')
assert '#0B1521' in style and '#D9B765' in style
assert len(style.encode('utf-8'))<65535
assert style.count('QString::fromUtf8(R"QSS(') == style.count(')QSS")') >= 2
assert all(len(part.encode('utf-8')) < 4000 for part in __import__('re').findall(r'QString::fromUtf8\(R"QSS\((.*?)\)QSS"\)', style, __import__('re').S))
assert 'QFrame#DesktopNavigation' in style and 'QToolButton#DesktopNavButton' in style
assert 'DashboardModeUpgradeFarm' in style and 'DashboardStatTile' in style
assert (root/'src/pages/DashboardPage.cpp').read_text(encoding='utf-8').count('DashStartButton')>0
print('PASS: compact shell and midnight gold palette preserved, QSS split into MSVC-safe literals')
