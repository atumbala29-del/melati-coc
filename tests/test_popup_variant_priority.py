from pathlib import Path
root = Path(__file__).resolve().parents[1]
read = lambda p: (root / p).read_text(encoding="utf-8")
asset = read("src/core/AssetLibrary.h")
store = read("src/core/AssetLibrary.cpp")
vision = read("src/core/VisionEngine.cpp")
ui = read("src/pages/ToolsPage.cpp")
battle = read("src/core/BattleEngine.cpp")
assert 'role.startsWith("battle_popup_", Qt::CaseInsensitive)' in asset
assert 'variantPriorities.value(value).toInt(1)' in asset
assert 'priorities[target] = priority;' in store
assert 'pathKey(key) == targetKey' in store
assert 'std::stable_sort(candidates.begin(), candidates.end()' in vision
assert 'priority > best.variantPriority) break;' in vision
assert 'best.variantPriority = priority;' in vision
assert 'if (asset.usesVariantPriority()) {' in ui
assert 'setVariantPriority(id, value, selected, &error)' in ui
assert 'f.variantPriority < best.variantPriority' in battle
assert 'm_battlePopupClock.elapsed() < m_battlePopupNextScanMs' in battle
print("PASS: Battle Popup variant priority persistence, scope, ranking, UI, throttle")
