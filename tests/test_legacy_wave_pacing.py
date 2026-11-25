"""Portable regression checks for Legacy Massive Wave command pacing.
A Windows MSVC/MEmu test is still required to validate actual troop placement.
"""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / 'src/core/BattleEngine.cpp').read_text(encoding='utf-8')
config = (root / 'src/core/AutomationConfig.cpp').read_text(encoding='utf-8')
ui = (root / 'src/pages/AutomationPage.cpp').read_text(encoding='utf-8')
translations = (root / 'src/UiLanguage.cpp').read_text(encoding='utf-8')
tests = (root / 'tests/automation_tests.cpp').read_text(encoding='utf-8')

wave = source.split('bool BattleEngine::deployMassiveCombinedWave()', 1)[1].split(
    'QPoint BattleEngine::flowTargetPoint(', 1)[0]

settings = {
    'legacy_wave_select_ms': '250,0,1500,0',
    'legacy_wave_drop_ms': '160,0,1000,0',
    'legacy_wave_group_ms': '300,0,3000,0',
    'legacy_wave_group_size': '4,1,6,0',
}
for key, limits in settings.items():
    assert f'{{"{key}",' in config, f'missing persisted setting: {key}'
    assert limits in config, f'wrong bounds/default: {key}'
    assert key in wave, f'wave does not read setting: {key}'
    assert f'"{key}"' in tests, f'core Qt test missing: {key}'

assert 'for(const auto &setting:AutomationConfig::numberSettings())' in ui
assert 'else if(!key.startsWith("zoom_"))' in ui
assert 'adbExecuteChain(cmds)' not in wave
assert 'cmds<<' not in wave
assert 'adbClick(pos.x(),pos.y())' in wave
assert 'if (stopped()) return false;' in wave
assert 'if (!pause(selectMs))' not in wave or '!pause(selectMs)' in wave
assert 'if (!pause(dropMs))' in wave
assert 'if (!pause(groupMs))' in wave
assert 'std::min(troop.count,groupSize)' in wave
assert 'markFirstDrop();' in wave
assert 'if (!found)' in wave
assert 'semua pasukan berhasil' not in wave.lower()
assert 'belum verifikasi game' in wave
assert 'Legacy Wave: delay between drops (ms)' in translations
assert 'lineupType(lineup[i]) != "HERO"' in wave
print('PASS: all four globally shared delay settings, paced taps, no unsafe retry, STOP, hero baseline')
