"""Static source regression checks; no Windows build or emulator required."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
read = lambda p: (root / p).read_text(encoding='utf-8')
battle = read('src/core/BattleEngine.cpp')
header = read('src/core/BattleEngine.h')
config = read('src/core/AutomationConfig.cpp')
ui = read('src/pages/AutomationPage.cpp')
profile = read('src/core/ProfileManager.cpp')
load = battle.split('void BattleEngine::loadBattlePopupConfig()', 1)[1].split('bool BattleEngine::handleBattlePopups()', 1)[0]
scan = battle.split('bool BattleEngine::handleBattlePopups()', 1)[1].split('bool BattleEngine::battleSleepInterruptible(', 1)[0]
wait = battle.split('bool BattleEngine::battleSleepInterruptible(', 1)[1].split('bool BattleEngine::surrenderBattle()', 1)[0]
assert '{"battle_popup_interval","Battle Popup: interval scan (s)",2.0,0.5,10.0,1}' in config
assert 'else if(!key.startsWith("zoom_"))' in ui
assert 'saveToolsAutomation(normalized)' in ui
assert 'config.automation = root.value("global_tools_automation")' in profile
assert 'QElapsedTimer m_battlePopupClock;' in header
assert 'm_battlePopupNextScanMs = 0;' in load and 'm_battlePopupClock.start();' in load
assert 'policy("battle_popup_interval")' in load
assert 'watcher.value("enabled").toBool(true)' in load and 'return asset.enabled;' in load
assert 'm_battlePopupWatchers.isEmpty()' in scan
assert scan.index('m_battlePopupClock.elapsed() < m_battlePopupNextScanMs') < scan.index('captureScreenshot(')
assert scan.index('if (!anyEligible()) return true;') < scan.index('captureScreenshot(')
assert 'nextScan = clock.elapsed() + interval;' in scan
assert 'm_battlePopupLastClickMs[id] = m_battlePopupClock.elapsed();' in scan
assert 'MaxConsecutiveActions = 10' in scan and 'while (handled < MaxConsecutiveActions' in scan
assert 'detectRoleOnImage(role, screen)' in scan and 'adbClick(match.x, match.y)' in scan
assert 'sleepInterruptible(wait)' in scan and 'if (!foundAny) return !stopped();' in scan
assert 'QElapsedTimer elapsed;' in wait and 'total - elapsed.elapsed()' in wait
assert wait.count('handleBattlePopups()') == 2  # call plus explanatory comment
assert 'elapsed += ' not in wait and 'if (remaining <= 0) break;' in wait
assert 'std::min<qint64>(250, remaining)' in wait
assert 'QThread' not in scan and 'std::thread' not in scan
print('PASS: global interval, independent monotonic scan gate, cooldown skip, popup chains, actual elapsed wait, no new worker')
