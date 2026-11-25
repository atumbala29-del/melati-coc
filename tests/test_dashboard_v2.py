"""Portable Dashboard 2.0 wiring regression (complements Windows Qt UI tests)."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
read = lambda name: (root / name).read_text(encoding="utf-8")
dashboard = read('src/pages/DashboardPage.cpp')
header = read('src/pages/DashboardPage.h')
theme = read('src/Theme.h')
translations = read('src/UiLanguage.cpp')
profile = read('src/core/ProfileManager.h')

for field in ('SessionDuration', 'SessionAttackCount', 'SessionWallCount', 'SessionRecoveryCount'):
    assert f'"{field}"' in dashboard, f'missing dashboard stat: {field}'
for part in ('DashboardUpgradeTargetsCard','DashboardRankContinuation',
             'DashboardModeUpgradeFarm','DashboardModeFarmOnly','DashboardModeRank',
             'DashboardAdvancedPanel','DashDisclosure'):
    assert f'"{part}"' in dashboard, f'missing UI component: {part}'
for key in ('upgradeWall','upgradeBuilding','upgradeHero','upgradeTroops',
            'eventAfterReturnHome','rankCompletedNextMode','spellDropMode'):
    assert key in dashboard and key in profile, f'legacy profile setting lost: {key}'
assert 'm_upgradeCard->setVisible(showUpgradeTargets)' in dashboard
assert 'const bool showUpgradeTargets = upgradeMode || (rankMode && m_btnAfterUpgrade->isChecked())' in dashboard
assert 'm_rankSettingsCard->setVisible(rankMode)' in dashboard
assert 'button->setEnabled(!running)' in dashboard
assert 'm_advancedPanel->setVisible(opened)' in dashboard
assert 'm_totalWalls' in dashboard and 'm_sessionWallCount->setText(QString::number(m_totalWalls));' in dashboard
assert 'recordWallsUpgraded(const QString &profileName, int count)' in dashboard
assert 'void DashboardPage::saveBattlePopupWatcher()' in dashboard
assert 'void DashboardPage::refreshCustomFlows()' in dashboard
assert 'upgrade_more_wall' not in dashboard
assert 'Wall · Upgrade More' in dashboard
assert 'DashboardSectionCard' in theme and 'DashOptionRow' in theme
for string in ('Target Auto Upgrade', 'Mode Operasi', 'PENGATURAN TAMBAHAN   ▾'):
    assert string in translations
print('PASS: Dashboard 2.0 UI states, old profile keys, runtime controls, wall counter, translations')
