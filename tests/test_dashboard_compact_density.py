"""Compact Extra sizing invariants for Midnight Gold Dashboard 2.0."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
source=(root/'src/pages/DashboardPage.cpp').read_text(encoding='utf-8')
style=(root/'src/Theme.h').read_text(encoding='utf-8')
main=(root/'src/MainWindow.cpp').read_text(encoding='utf-8')
toggle=(root/'src/widgets/ToggleSwitch.cpp').read_text(encoding='utf-8')
for marker in ('pageLayout->setContentsMargins(6, 4, 6, 5);',
    'pageLayout->setSpacing(3);', 'auto *heroLayout = Studio::cardLayout(hero, 5);',
    'button->setMinimumHeight(22);', 'tag->setFixedSize(20, 17);',
    'm_advancedPanel->hide();', 'm_advancedPanel->setVisible(opened)',
    'm_upgradeCard->setVisible(showUpgradeTargets)',
    'm_rankSettingsCard->setVisible(rankMode)',
    'm_sessionWallCount->setText(QString::number(m_totalWalls));'):
    assert marker in source, marker
assert source.count('button->setMinimumHeight(22);') == 2
assert 'return QSize(29, 16);' in toggle
assert 'resize(740, 520)' in main and 'setMinimumSize(720, 520)' in main
assert 'font-size: 7.4pt;' in style and 'min-height: 20px; font-size: 7.3pt;' in style
assert 'min-height: 22px; max-height: 22px;' in style
parts=re.findall(r'QString::fromUtf8\(R"QSS\((.*?)\)QSS"\)',style,re.S)
assert len(parts)>=2 and max(len(part.encode('utf-8')) for part in parts)<4000
for color in ('#0B1521','#D9B765','#112232'):
    assert color in style
for marker in ('DashboardModeUpgradeFarm','UpgradeWallToggle','DashboardAdvancedPanel'):
    assert marker in source
print('PASS: extra compact dimensions, profile/runtime bindings, QSS MSVC-safe chunks')
