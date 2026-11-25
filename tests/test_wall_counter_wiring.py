"""Portable static regression for Wall counter event path (Qt runtime tests in automation_tests.cpp).

Run: python tests/test_wall_counter_wiring.py
"""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
read = lambda f: (root / f).read_text(encoding='utf-8')
engine = read('src/core/RuntimeEngine.cpp')
engine_h = read('src/core/RuntimeEngine.h')
dashboard = read('src/pages/DashboardPage.cpp')
dashboard_h = read('src/pages/DashboardPage.h')
main = read('src/MainWindow.cpp')

a = engine.index('if (stopped() || !adbClick(target.center.x(),target.center.y())) return;')
b = engine.index('noteWallsUpgraded(selected);', a)
c = engine.index('if (!sleepInterruptible(wait)) return;', b)
assert a < b < c, 'Payment must be counted before the interruptible settle sleep'
assert engine.count('noteWallsUpgraded(selected);') == 1, 'Payment counted exactly once'
assert 'emit m_owner->wallsUpgraded(m_snapshot.profileName, wallCount);' in engine
assert engine.count('snapshot.profileName = m_hasLaunchProfileData && !m_launchProfileName.isEmpty()') == 2
assert engine.count('? m_launchProfileName : m_profileManager->activeProfile();') == 2
assert 'm_secondaryLaunchProfile);' in main
assert 'connect(m_secondaryRuntime, &RuntimeEngine::wallsUpgraded, dashboardPage,' in main
assert 'wallsUpgraded(const QString &profileName, int selectedWallCount)' in engine_h
assert '&DashboardPage::recordWallsUpgraded, Qt::QueuedConnection' in main
assert 'void DashboardPage::recordWallsUpgraded(const QString &profileName, int count)' in dashboard
start = dashboard.index('void DashboardPage::recordWallsUpgraded(')
assert '!m_runtimeRunning' not in dashboard[start:start+1600], 'Late events must be processed after STOP'
assert 'm_totalWalls+=delta;' in dashboard, 'UI must update before disk write'
assert 'm_pendingWallDeltas[profile]+=delta;' in dashboard
assert 'QSaveFile output(path);' in dashboard and 'QLockFile lock(path+".lock")' in dashboard
assert 'm_pendingWallDeltas.remove(profileName);' in dashboard
assert 'void DashboardPage::flushPendingWallTotals()' in dashboard
assert '&DashboardPage::wallCounterMessage' in main
assert 'void recordWallsUpgraded(const QString &profileName, int count);' in dashboard_h
assert 'recordWallsUpgraded(profiles.activeProfile(),2);' in read('tests/automation_tests.cpp')
print('PASS: queued per-profile Wall payment signal, immediate UI count, atomic persistence, retry, stop-race regression')
