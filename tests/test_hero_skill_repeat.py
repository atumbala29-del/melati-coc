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
assert 'for (int click = 0; click < clicks; ++click)' in activate
assert 'if (stopped()) return false;' in activate
assert activate.index('if (!adbClick(') < activate.index('m_heroSkillsActivated.insert(id);')
assert 'click + 1 < clicks && delay > 0.0 && !battleSleepInterruptible(delay)' in activate
assert 'm_heroSkillsActivated.contains(id)' in activate
assert 'activateHeroNow(item.assetId' in battle and '"LEGACY TIMER"' in battle
assert 'm_heroSkillsActivated.clear();' in battle
print('PASS: per-hero settings, legacy defaults, shared trigger path, bounded repeat, interruptible inter-click wait and duplicate guard')
