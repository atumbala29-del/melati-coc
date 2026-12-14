"""Static source checks for per-hero click count/delay. No emulator or build."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
read = lambda p: (root/p).read_text(encoding='utf-8')
h=read('src/core/ProfileManager.h')
p=read('src/core/ProfileManager.cpp')
ui=read('src/pages/LineupPage.cpp')
battle=read('src/core/BattleEngine.cpp')
activate=battle.split('bool BattleEngine::activateHeroNow(',1)[1].split('void BattleEngine::noteSpellDropped()',1)[0]
assert 'int heroSkillClicks = 1;' in h and 'double heroSkillDelaySeconds = 0.5;' in h
for key,default in [('hero_skill_clicks','toInt(1)'),('hero_skill_delay_seconds','toDouble(0.5)')]:
    assert 'json["'+key+'"]' in p and 'json.value("'+key+'").'+default in p
assert 'heroClicksSpin = new ScrollSafeSpinBox;' in ui
assert 'heroDelaySpin = new ScrollSafeDoubleSpinBox;' in ui
assert 'setHeroSkillClicks(index,value)' in ui and 'setHeroSkillDelaySeconds(index,value)' in ui
assert 'heroDelaySpin->setEnabled(heroClicksSpin->value()>1)' in ui
assert 'qBound(1, hero.heroSkillClicks, 10)' in activate
assert 'qBound(0.0, hero.heroSkillDelaySeconds, 10.0)' in activate
assert activate.count('resolveLineupPosition(')==1
tap=battle.split('bool BattleEngine::tapHeroSkill(',1)[1].split('bool BattleEngine::dispatchHeroRepeats()',1)[0]
dispatch=battle.split('bool BattleEngine::dispatchHeroRepeats()',1)[1].split('bool BattleEngine::activateHeroNow(',1)[0]
wait=battle.split('bool BattleEngine::battleSleepInterruptible(',1)[1].split('bool BattleEngine::surrenderBattle()',1)[0]
atomic=battle.split('bool BattleEngine::adbAtomicSelectAndDrop(',1)[1].split('bool BattleEngine::adbExecuteChain(',1)[0]
assert 'm_heroSkillsActivated.contains(id)' in activate
assert 'tapHeroSkill(skill)' in activate and 'if (clicks > 1) m_pendingHeroSkills.append(skill)' in activate
assert 'stopped()' in tap and tap.index('if (!adbClick(') < tap.index('m_heroSkillsActivated.insert(skill.id)')
assert 'skill.nextMs = m_heroSkillClock.elapsed() + skill.intervalMs;' in tap
assert 'm_heroSkillClock.elapsed() >= skill.nextMs' in dispatch
assert 'm_pendingHeroSkills.removeAt(i)' in dispatch
for body in (activate, tap, dispatch):
    assert not any(block in body for block in ('battleSleepInterruptible(', 'sleepInterruptible(', 'QTimer', 'QThread', 'std::thread'))
assert 'dispatchHeroRepeats' not in atomic
assert wait.index('!handleBattlePopups()') < wait.index('!dispatchHeroRepeats()')
assert 'skill.nextMs - now' in wait
assert 'activateHeroNow(item.assetId' in battle and '"LEGACY TIMER"' in battle
assert 'm_heroSkillsActivated.clear();' in battle and 'm_pendingHeroSkills.clear();' in battle
print('PASS: nonblocking hero repeats, trigger guards, per-hero timing and atomic spell gestures')
