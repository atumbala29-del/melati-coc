"""Static integration checks for Wall navigation cleanup (no Qt/ADB needed)."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
r = (root / 'src/core/RuntimeEngine.cpp').read_text(encoding='utf-8')
t = (root / 'src/pages/ToolsPage.cpp').read_text(encoding='utf-8')
wall = r[r.index('    void runWallUpgradeMore()'):r.index('    SearchResult runEnemySearchLoop()')]
prepare = r[r.index('    bool prepareWall()'):r.index('    bool hasRole(')]
assert 'adbBack(' not in wall + prepare
assert 'm_wallNavigationTouched' not in r
cleanup = wall[wall.index('    bool restoreHomeAfterWall()'):wall.index('    void runWallUpgrade()')]
assert cleanup.count('captureScreen()') == 1
assert cleanup.index('detectRoleOnImage("exit_game_cancel", screen)') < cleanup.index('detectRoleOnImage("attack", screen)')
assert cleanup.index('detectRoleOnImage("close_popup", screen)') < cleanup.index('detectRoleOnImage("attack", screen)')
assert 'if (cancel.found || close.found)' in cleanup
assert 'if (stopped() || !adbClick(button.x, button.y)) break;' in cleanup
assert 'maxAttempts = 5' in cleanup and 'maxCloseClicks = 2' in cleanup
assert 'ok_popup' not in cleanup and 'upgrade_confirm' not in cleanup
assert 'else if (detectRoleOnImage("attack", screen).found)' in cleanup
assert 'return !stopped();' in cleanup and cleanup.rstrip().endswith('return false;\n    }')
assert 'cycle > 0 && !restoreHomeAfterWall()' in wall
assert 'runWallUpgradeMore();\n        if (!stopped() && !m_searchRestartBlocked && !restoreHomeAfterWall())' in wall
assert 'if (m_searchRestartBlocked) return false;' in wall
assert 'if (m_searchRestartBlocked || stopped()) return;' in r
start = r[r.index('    bool run('):r.index('    bool runWithAutoRestart(')]
assert start.index('runUpgradePlans();') < start.index('if (m_searchRestartBlocked)') < start.index('runFindEnemyFlow()')
assert 'if (m_searchRestartBlocked)' in r[r.index('    bool runWithAutoRestart('):]
assert '{"exit_game_cancel", "Exit Game Cancel Button", "buttons", false, false}' in t
print('PASS: Wall success/failure cleanup has no Back, optional Cancel/Close matched on current frame, bounded retries, Home and restart gates')
