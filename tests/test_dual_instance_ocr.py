"""Source integration checks; not a substitute for live Windows/MEmu tests."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
read=lambda p:(root/p).read_text(encoding='utf-8')
main=read('src/MainWindow.cpp'); runtime=read('src/core/RuntimeEngine.cpp')
ocr=read('src/core/OcrEngine.cpp'); zoom=read('src/core/ZoomStep.cpp'); battle=read('src/core/BattleEngine.cpp')
tools=read('src/pages/ToolsPage.cpp')
assert main.count('new RuntimeEngine')==2
assert 'pages->addWidget(createInstancesPage());' in main
assert 'cfg.port==m_secondaryPort || name==m_secondaryLaunchProfile' in main
assert 'profileManager->loadConfig(name).port!=port' in main
assert 'name!=primary' in main
assert 'm_dualStartTimer->start(1500)' in main
assert 'm_dualStartTimer->stop()' in main
assert 'm_secondaryRuntime->stop()' in main and 'm_primaryRuntime->stop()' in main
assert 'm_secondaryRuntime->setLaunchProfileData(config,profileManager->loadDashboard(m_secondaryLaunchProfile),profileManager->loadLineup(m_secondaryLaunchProfile),m_secondaryLaunchProfile)' in main
assert 'm_launchProfileName : m_profileManager->activeProfile()' in runtime
assert 'm_secondaryLog->appendPlainText' in main
assert 'GetSystemTimes' in main and 'GlobalMemoryStatusEx' in main
assert 'std::mutex hostInputMutex' in zoom
assert 'indexes.size() == 1' not in runtime[runtime.index('int memuVmIndex('):runtime.index('bool zoomOutHomeBeforeAttack(')]
assert 'indexes.size()==1' not in battle[battle.index('int BattleEngine::memuVmIndex('):battle.index('bool BattleEngine::zoomOutFlow(')]
assert 'QTemporaryDir temp' not in ocr and 'process.closeWriteChannel()' in ocr
pair=ocr[ocr.index('HomeOcrDebugResult OcrEngine::readSinglePair'):ocr.index('HomeOcrDebugResult OcrEngine::debugHomeResources')]
assert pair.count('captureScreenshot(')==1
assert 'screenshot.copy(goldArea)' in pair and 'screenshot.copy(elixirArea)' in pair
assert 'runTesseract(gold, result.tesseractPath' in pair and 'runTesseract(elixir, result.tesseractPath' in pair
assert 'readSinglePair(false, true)' in ocr and 'readSinglePair(false, false)' in ocr
assert 'readSinglePair(true, true)' in ocr and 'readSinglePair(true, false)' in ocr
assert pair.count('runTesseract(') == 2
assert 'result.attempts = 1;' in pair and 'mode=%3 frames=%4 tess=%5' in pair
assert all(x not in ocr for x in ('confirmReading(', 'verifier.observe', 'fastEligible(', 'QThread::msleep'))
assert 'tessedit_create_tsv=1' in ocr
assert 'ResourceConsensus::singlePassPsm' in ocr
assert 'processResourceOcr(goldCrop)' in pair and 'processResourceOcr(elixirCrop)' in pair
assert 'result.gold = g; result.elixir = e;' in pair and 'diagnostic("SINGLE")' in pair
assert 'OMP_THREAD_LIMIT' in ocr
assert 'TES OCR ENEMY' in tools and 'debugEnemyLoot()' in tools
assert runtime.count('workerOcr.setStopCheck')==2
error=runtime[runtime.index('if (!loot.error.isEmpty())'):runtime.index('            else\n',runtime.index('if (!loot.error.isEmpty())'))]
assert 'Skip enemy: OCR invalid' in error and 'previousGold = previousElixir = -1' in error
assert 'SearchResult::RestartHome' not in error and 'adbBack()' not in error and 'continue;' not in error
assert 'consecutiveOcrErrors' not in runtime
assert 'log("[OCR SINGLE] " + loot.diagnostic);' in runtime
assert 'log("[OCR SINGLE] " + home.diagnostic);' in runtime
print('PASS: dual runtime wiring, profile/port isolation, STOP, host lock, same-frame OCR, single-pass OCR, shared test/runtime')
