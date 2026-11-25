"""Static regression checks: the retired Single Wall engine must stay unreachable.

Run with: python tests/test_upgrade_more_only.py
Portable and independent of Qt; does not replace the Windows runtime tests.
"""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
read = lambda path: (root / path).read_text(encoding='utf-8')
engine = read('src/core/RuntimeEngine.cpp')
dashboard = read('src/pages/DashboardPage.cpp')
profile = read('src/core/ProfileManager.cpp')
config = read('src/core/AutomationConfig.cpp')

assert 'runWallUpgradeOneByOne' not in engine, 'Legacy Single Wall function still present'
assert 'upgradeMoreWall' not in engine + dashboard + profile + read('src/core/ProfileManager.h')
assert 'm_upgradeToggle' not in dashboard + read('src/pages/DashboardPage.h')
assert 'Upgrade Wall Banyak' not in dashboard
assert not re.search(r'\{"wall_consecutive"\s*,', config), 'Old Single Wall timing setting remains visible'
assert 'r.remove("wall_consecutive")' in config, 'Old timing key not migrated'
assert 'const int maxCycles=std::min(2,int(policy("wall_cycles")))' in engine
assert 'runWallUpgradeMore();' in re.search(r'void runWallUpgrade\(\).*?\n    }', engine, re.S).group()
assert 'if (checkHomeResources())' in engine and 'runWallUpgrade();' in engine
assert 'option(QStringLiteral("Wall · Upgrade More")' in dashboard
assert '"upgrade_more_wall"' not in profile, 'Obsolete toggle should not be read or serialized'
assert 'wallSelectionAfterAction(selected,"ADD_WALL")' in engine
assert 'wallSelectionAfterAction(selected,"REMOVE_WALL")' in engine
assert 'noteWallsUpgraded(selected);' in engine
print('PASS: Upgrade More is the only Wall method, old profile keys ignored, Add/Remove/Wall count preserved')
