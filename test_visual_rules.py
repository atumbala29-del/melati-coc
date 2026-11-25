"""Portable vision smoke test, no Qt required (does not replace C++ runtime test)."""
from pathlib import Path
import cv2,numpy as np
p=Path(__file__).parent/'tests/fixtures'
def masked_score(live,templ):
 h,w=templ.shape[:2]
 mask=np.full((h,w),255,dtype=np.uint8);mask[:round(h*.30),:round(w*.73)]=0
 corr=cv2.matchTemplate(cv2.cvtColor(live,cv2.COLOR_BGR2GRAY),cv2.cvtColor(templ,cv2.COLOR_BGR2GRAY),cv2.TM_CCOEFF_NORMED,mask=mask)
 return float(np.max(corr))
def icon_ratios(img):
 h,w=img.shape[:2]
 roi=cv2.cvtColor(img[:round(h*.42),round(w*.68):],cv2.COLOR_BGR2HSV)
 gold=cv2.inRange(roi,(18,80,100),(38,255,255))
 elixir=cv2.inRange(roi,(135,75,90),(170,255,255))
 return np.count_nonzero(gold)/gold.size,np.count_nonzero(elixir)/elixir.size

gold=cv2.imread(str(p/'real_gold_active.png'))
elixir_white=cv2.imread(str(p/'real_elixir_active.png'))
elixir_red=cv2.imread(str(p/'real_elixir_red.png'))
assert all(x is not None for x in (gold,elixir_white,elixir_red))
elixir_red=cv2.resize(elixir_red,(elixir_white.shape[1],elixir_white.shape[0]))
gold_ratio,gold_purple=icon_ratios(gold)
beige_ratio,purple_ratio=icon_ratios(elixir_red)
print(f'gold yellow={gold_ratio:.3f} purple={gold_purple:.3f}')
print(f'elixir_red beige_yellow={beige_ratio:.3f} purple={purple_ratio:.3f}')
assert purple_ratio>0.035
assert beige_ratio>purple_ratio*1.50, 'Regression used to reject valid Elixir because beige ratio exceeds purple.'
assert gold_purple<0.025 and gold_ratio>0.045
print(f'Elixir white->red masked match: {masked_score(elixir_red,elixir_white):.3f}')
assert masked_score(elixir_red,elixir_white)>.78
assert masked_score(gold,elixir_white)<.98
print('PASS portable icon-color/masked-template smoke test')
