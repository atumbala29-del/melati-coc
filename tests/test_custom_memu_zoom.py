"""Static cross-layer checks for opt-in MEmu Ctrl+Wheel zoom.
Run with `python tests/test_custom_memu_zoom.py`.
These checks cannot substitute for MSVC/MEmu integration tests.
"""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
read=lambda p:(ROOT/p).read_text(encoding='utf-8')
a=read('src/pages/AutomationPage.cpp')
z=read('src/core/ZoomStep.cpp')
c=read('src/core/AutomationConfig.cpp')
r=read('src/core/RuntimeEngine.cpp')
b=read('src/core/BattleEngine.cpp')
d=read('src/widgets/ZoomCaptureDialog.cpp')
cm=read('CMakeLists.txt')
assert 'm_zoomMethod->addItem(t("MEmu Native' in a
assert 'm_zoomMethod->addItem(t("MEmu Ctrl+Wheel' in a
assert 'm_zoomMethod->currentData().toString()' in a
assert 'm_draft["zoom_method"]=m_zoomMethod->currentData().toString();' in a
assert 'ZoomSelectPoint' in a and 'ZoomTestOneStep' in a
assert 'ZoomCaptureDialog dialog(image,cfg,m_vision,this)' in a
assert 'm_numbers["zoom_center_x"]->setValue' in a
assert 'ZoomStep::ctrlWheelZoom(memuc,delta/10,image.size(),cfg,1,hooks,&error)' in a
assert 'input.value("zoom_method").toString()=="MEMU_WHEEL"' in c
assert 'MEMU_WHEEL' in r and 'ZoomStep::ctrlWheelZoom(memuc,vmIndex,screenshot.size()' in r
assert 'MEMU_WHEEL' in b and 'ZoomStep::ctrlWheelZoom(memuc,vm,screenshot.size()' in b
assert 'resolveMEmuHwnd' in z and 'IsWindowVisible' in z
assert 'findGameViewport' in z and 'EnumChildWindows' in z and 'ClientToScreen' in z
assert 'SetForegroundWindow' in z and 'GetForegroundWindow' in z
assert 'SetCursorPos' in z and 'GetCursorPos' in z
assert 'MOUSEEVENTF_WHEEL' in z and 'VK_CONTROL' in z and 'SendInput' in z
assert 'GetAsyncKeyState' in z and 'IsIconic' in z and 'zoom_settle_ms' in z
assert 'zoom_start_radius' not in d and 'ZoomCaptureStartRadius' not in d
assert 'target_link_libraries(Melati PRIVATE user32)' in cm
assert "opt-in MEmu Ctrl+Wheel survives normalization" in read("tests/automation_tests.cpp")
assert 'QImage' in read('src/core/RuntimeEngine.cpp')
print('PASS: default/native migration, opt-in config, screenshot selection, runtime & flow, verified HWND, safe Windows input wiring')
