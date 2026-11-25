"""Source integration checks for the enemy OCR skip and navigation guards."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
r = (root/'src/core/RuntimeEngine.cpp').read_text(encoding='utf-8')
o = (root/'src/core/OcrEngine.cpp').read_text(encoding='utf-8')
s = r[r.index('    SearchResult runEnemySearchLoop()'):r.index('    bool sleepRandomRest()')]
err = s[s.index('if (!loot.error.isEmpty())'):s.index('            else\n',s.index('if (!loot.error.isEmpty())'))]
assert 'Skip enemy: OCR invalid' in err and 'consecutiveStuck = 0' in err
assert all(x not in err for x in ('return ', 'continue;', 'adbBack', 'checkAndRecover', 'TargetFound'))
assert s.index('if (stopped()) return SearchResult::Stopped;') < s.index('if (!loot.error.isEmpty())')
assert s.index('return SearchResult::TargetFound;') < s.index('if (!clickRole("next", true, 5, 0.5))') < s.index('policy("next_wait")')
assert s.count('->readEnemyLoot()') == 1 and 'consecutiveOcrErrors' not in s
nav = s[s.index('if (!clickRole("next", true, 5, 0.5))'):s.index('policy("next_wait")')]
assert 'checkAndRecover()' in nav and 'detectRole("attack").found' in nav and 'SearchResult::Error' in nav
assert 'adbBack()' not in nav
click = r[r.index('    bool clickRole('):r.index('    VisionMatch waitForRole(')]
assert click.count('!adbClick(found.x, found.y)') == 2
assert 'if (!waitForRole("attack", 8.0).found)' in r and 'm_searchRestartBlocked = true;' in r
assert r.index('if (m_searchRestartBlocked)') < r.index('AutomationConfig::restartAllowed')
assert 'm_searchRestartBlocked = !detectRole("attack").found;' in r
home = r[r.index('    bool checkHomeResources()'):r.index('    SearchResult runEnemySearchLoop()')]
assert home.index('if (!detectRole("attack").found)') < home.index('->readHomeResources()') < home.index('runWallUpgrade();')
pair = o[o.index('HomeOcrDebugResult OcrEngine::readSinglePair'):o.index('HomeOcrDebugResult OcrEngine::debugHomeResources')]
assert pair.count('captureScreenshot(') == 1 and pair.count('runTesseract(') == 2
assert 'result.attempts = 1;' in pair
assert 'ResourceConsensus::exceedsEnemyLootLimit' in pair and 'OUT_OF_RANGE' in pair
assert pair.index('ResourceConsensus::exceedsEnemyLootLimit') < pair.index('result.gold = g; result.elixir = e;')
print('PASS: invalid enemy OCR falls through to Next, valid loot uses thresholds, STOP, single-pass OCR, navigation guard, safe auto-restart')
