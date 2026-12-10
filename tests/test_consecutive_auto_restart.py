"""Static regression checks for restart counter wiring (no build)."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
s = (root / 'src/core/RuntimeEngine.cpp').read_text(encoding='utf-8')
run = s.split('    bool runWithAutoRestart(QString *message)', 1)[1].split('    bool runCustomFlowOnlyWithAutoRestart(', 1)[0]
reset = s.split('    void recordCompletedBattle()', 1)[1].split('    qint64 m_lastWallCheckBattle', 1)[0]
assert s.count('if (battleOk && !stopped()) recordCompletedBattle();') == 2
assert '++m_completedBattles;' in reset
assert 'if (m_consecutiveAutoRestarts > 0)' in reset
assert 'm_consecutiveAutoRestarts = 0;' in reset
assert run.count('m_consecutiveAutoRestarts = 0;') == 1
assert 'restartAllowed(m_consecutiveAutoRestarts,' in run
assert '++m_consecutiveAutoRestarts;' in run
assert run.index('if (m_searchRestartBlocked)') < run.index('restartAllowed(')
assert 'if (!adbOnlineForAutoRestart())' in run
assert 'if (stopped())' in run
assert 'm_completedBattles = 0;' in s
assert 'Batas restart berturut-turut' in (root / 'src/core/AutomationConfig.cpp').read_text(encoding='utf-8')
print('PASS: consecutive restart budget, both modes, completed-battle reset and existing safety guards')
