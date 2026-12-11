"""Static wiring checks for native Qt window persistence; not a Windows GUI test."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
source = (root / 'src/MainWindow.cpp').read_text(encoding='utf-8')
header = (root / 'src/MainWindow.h').read_text(encoding='utf-8')
main = (root / 'src/main.cpp').read_text(encoding='utf-8')
ctor = source.split('MainWindow::MainWindow(',1)[1].split('QString MainWindow::windowStatePath()',1)[0]
capture = source.split('void MainWindow::captureWindowGeometry()',1)[1].split('void MainWindow::saveWindowState()',1)[0]
save = source.split('void MainWindow::saveWindowState()',1)[1].split('void MainWindow::restoreRememberedWindowGeometry()',1)[0]
restore = source.split('void MainWindow::restoreRememberedWindowGeometry()',1)[1].split('void MainWindow::scheduleWindowStateSave()',1)[0]
schedule = source.split('void MainWindow::scheduleWindowStateSave()',1)[1].split('void MainWindow::moveEvent(',1)[0]
close = source.split('void MainWindow::closeEvent(',1)[1].split('QWidget *MainWindow::createNavigationBar()',1)[0]
assert 'bool m_windowGeometryReady = false;' in header
assert ctor.index('restoreRememberedWindowGeometry();') < ctor.index('m_windowGeometryReady = true;')
assert 'MainWindow window;' in main and 'window.show();' in main
assert '!m_windowGeometryReady' in capture and 'isMinimized()' in capture
assert 'm_lastWindowGeometry = saveGeometry();' in capture
assert 'root["version"] = 6;' in save and 'm_lastWindowGeometry.toBase64()' in save
assert 'file.cancelWriting()' in save and 'if (!file.commit())' in save
assert '!m_windowGeometryReady' in save
assert restore.index('restoreGeometry(native)') < restore.index('const bool hasExplicitRect')
assert 'stateVersion < 5' not in restore
assert 'QGuiApplication::screenAt(requested.center())' in restore
assert 'captureWindowGeometry();' in schedule and 'm_windowStateSaveTimer->start();' in schedule
assert '!m_windowGeometryReady' in schedule and 'isMinimized()' in schedule
assert close.index('saveWindowState();') < close.index('stopAllInstances();')
assert 'if (!m_closing)' in close and close.count('saveWindowState();') == 1
assert 'assetLibrary->globalPath("window_state.json")' in source
print('PASS: startup guard, native geometry, legacy fallback, minimized snapshot, close-before-stop, atomic save')
