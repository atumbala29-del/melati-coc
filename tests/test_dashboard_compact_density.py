"""Native Teal Gold layout source checks."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
read=lambda p:(root/p).read_text(encoding='utf-8')
main=read('src/MainWindow.cpp')
dash=read('src/pages/DashboardPage.cpp')
assert 'resize(1024, 740)' in main and 'setMinimumSize(740, 520)' in main
assert 'sidebarScroll->setWidgetResizable(true)' in main
assert 'sidebarScroll->setFixedWidth(190)' in main
assert 'scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded)' in dash
assert 'm_upgradeCard->setEnabled(showUpgradeTargets)' in dash
assert 'm_rankSettingsCard->setVisible(true)' in dash
assert 'm_sessionWallCount->setText(QString::number(m_totalWalls));' in dash
assert 'QSize(32, 18)' in read('src/widgets/ToggleSwitch.cpp')
for name in ('DashboardModeUpgradeFarm','UpgradeWallToggle','DashboardAdvancedPanel'):
    assert name in dash
print('PASS: native sidebar and dashboard layout source checks')
