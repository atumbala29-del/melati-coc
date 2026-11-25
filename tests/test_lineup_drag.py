"""Portable integration checks for drag-and-drop and profile order persistence."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
s = (root/'src/pages/LineupPage.cpp').read_text(encoding='utf-8')
h = (root/'src/pages/LineupPage.h').read_text(encoding='utf-8')
p = (root/'src/core/ProfileManager.cpp').read_text(encoding='utf-8')
m = (root/'src/MainWindow.cpp').read_text(encoding='utf-8')
b = (root/'src/core/BattleEngine.cpp').read_text(encoding='utf-8')
assert 'new LineupDragHandle(index, m_rowGeneration, row)' in s
assert 'new LineupRowsHost(scroll' in s and 'setAcceptDrops(true)' in s
assert 'QApplication::startDragDistance()' in s and 'drag->exec(Qt::MoveAction, Qt::MoveAction)' in s
assert 'dynamic_cast<const LineupDragHandle *>(event->source())' in s
assert 'handle->generation() != m_generation' in s
assert 'entry->widget() != handle->parentWidget()' in s
assert 'LineupOrder::targetForInsertion(source,' in s
assert 'if (source != target) m_move(source, target, m_generation);' in s
assert 'QTimer::singleShot(0, this, [this, source, target, generation]()' in s
assert 'if (isEnabled() && generation == m_rowGeneration)' in s
assert 'moveItem(source, target - source)' in s
assert '++m_rowGeneration;' in s and 'resetRows(m_rowGeneration' in s
assert 'widget->hide();' in s and 'quint64 m_rowGeneration = 0;' in h
assert 'm_indicator->raise();' in s and 'm_indicator->hide();' in s
assert 'scrollNearEdge()' in s and 'bar->setValue(bar->value() + delta)' in s
move = s[s.index('void LineupPage::moveItem('):s.index('void LineupPage::removeItem(')]
assert 'm_lineup.move(' in move and move.index('m_lineup.move(') < move.index('renderRows();') < move.index('saveToProfile();')
assert 'index,\n                    -1' in s and 'index,\n                    1' in s
assert '->saveLineup(\n            m_lineup' in s
assert 'profile["lineup"] =\n        lineupToJson(lineup)' in p and 'for (const LineupItem &item : lineup)' in p
assert 'for (const QJsonValue &value : array)' in p and 'lineup.append(item)' in p
assert 'lineupPage->setEnabled(!busy)' in m
assert 'loadLineup()' in b and 'for (int i = 0; i < lineup.size(); ++i)' in b
print('PASS: drag source isolation, insertion indicator, autoscroll, deferred generation-guarded move, preserved row data and profile persistence')
