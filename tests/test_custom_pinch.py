"""Static wiring checks only; no Windows build or emulator is required."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
read=lambda p:(root/p).read_text(encoding='utf-8')
h=read('src/core/CustomPinch.h')
a=read('src/pages/AutomationPage.cpp')
c=read('src/core/AutomationConfig.cpp')
for key in ('ABS_MT_SLOT','ABS_MT_POSITION_X','ABS_MT_POSITION_Y','ABS_MT_TRACKING_ID','INPUT_PROP_DIRECT','test -w','getevent -lp','MELATI_PINCH_OK'):
    assert key in h,key
# Qt's slots macro must not collide with a member declaration or access.
assert 'Axis x, y, touchSlots, tracking, pressure, major;' in h
assert 'd.slots' not in h and 'd.touchSlots' in h
assert 'add(3,47,slot)' in h and 'add(3,57,slot+1)' in h
assert 'add(3,57,-1)' in h and 'add(0,0,0)' in h
assert 'trap \'release\' 0' in h and 'releaseCommands(d,true)' in h
assert 'candidates.size()!=1' in h and 'p.start(adb,{"-s",serial,"shell",command})' in h
assert 'input swipe' not in h.split('namespace CustomPinch',1)[1]
assert 'adb root' not in h and 'su -c' not in h
assert 'QPointF::dotProduct(after,delta)>0' in h and 'finish>start*.85' in h
assert 'zoom_pinch_points' in a and 'selectPoints(this,image,"Pinch: 1=A start, 2=A end, 3=B start, 4=B end",4,4)' in a
assert 'm_profiles->saveToolsAutomation(normalized)' in a
assert 'zoom_duration_ms' in a and 'zoom_pinch_rotation' in a
assert '"CUSTOM_PINCH" : "MEMU"' in c
for f,anchor in [('src/core/RuntimeEngine.cpp','bool zoomOutHomeBeforeAttack('),('src/core/BattleEngine.cpp','bool BattleEngine::zoomOutFlow(')]:
    code=read(f).split(anchor,1)[1]
    assert code.index('CUSTOM_PINCH') < code.index('findMemucExecutable()')
    assert 'CustomPinch::run(adbPath(),adbDevice(),screenshot.size(),' in code
print('PASS: Protocol B capability checks, both slots, synchronized frames, release, per-device targeting, global setup, both runtime paths')
