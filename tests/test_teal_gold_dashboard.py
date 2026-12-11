"""Source wiring checks for the new native shell; no rendering or compilation."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
read=lambda p:(root/p).read_text(encoding='utf-8')
main=read('src/MainWindow.cpp')
dash=read('src/pages/DashboardPage.cpp')
assert 'central->setObjectName("TealGoldRoot")' in main
assert 'bodyLayout->addWidget(sidebarScroll)' in main
for action in ('loadSelectedProfile','saveSelectedProfile','createNewProfile','deleteSelectedProfile'):
    assert '&MainWindow::'+action in main
assert 'if(m_profileControls)m_profileControls->setEnabled(!busy);' in main
assert 'if(m_languageCombo)m_languageCombo->setEnabled(!busy);' in main
assert 'pages->addWidget(createInstancesPage());' in main
for card,weight in [('game',23),('edition',27),('contextCard',23),('session',24)]:
    assert f'overview->addWidget({card},{weight})' in dash
assert dash.index('modeLayout->addLayout(spellRow)')<dash.index('pageLayout->addWidget(modeCard)')
assert 'lowerCards->addWidget(m_upgradeCard,1)' in dash
assert 'lowerCards->addWidget(advancedCard,1)' in dash
assert 'm_btnAfterFarm->setEnabled(rankMode && !m_runtimeRunning)' in dash
for action in ('startRuntimeRequested','stopRuntimeRequested','attackNowRequested','saveToProfile','saveSpellDropMode','saveBattlePopupWatcher'):
    assert '&DashboardPage::'+action in dash
assert 'm_customFlowCard->setVisible(visibleCount > 0)' in dash
assert 'm_licenseRemainingLabel=Studio::label' in dash
assert 'Developer Offline' in dash
print('PASS: native layout, profile actions, runtime connections and existing license fields')
