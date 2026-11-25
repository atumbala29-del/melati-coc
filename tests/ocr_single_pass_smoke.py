"""Optional OpenCV Python equivalent of the resource image mask + real Tesseract TSV.
Requires Python cv2/numpy, g++ and Tesseract on PATH. Does not compile the Qt application.
Run: python tests/ocr_single_pass_smoke.py
"""
import cv2 as c,numpy as n, subprocess
from pathlib import Path
from tempfile import TemporaryDirectory
import os
ROOT=Path(__file__).resolve().parent

def proc(crop):
 im=c.resize(crop,None,fx=3,fy=3,interpolation=c.INTER_CUBIC);lo=im.min(2);hi=im.max(2)
 mask=((lo>165)&((hi-lo)<=70)).astype('uint8')*255
 if c.countNonZero(mask)<max(8,mask.size//200):
  gr=c.cvtColor(im,c.COLOR_BGR2GRAY); k=max(7,(mask.shape[0]//3)|1); con=c.morphologyEx(gr,c.MORPH_TOPHAT,c.getStructuringElement(c.MORPH_RECT,(k,k))); _,mask=c.threshold(con,0,255,c.THRESH_BINARY|c.THRESH_OTSU)
 count,lab,stats,cent=c.connectedComponentsWithStats(mask,8);glyphs=[]; h,w=mask.shape
 for i,(x,y,ww,hh,area) in enumerate(stats[1:],1):
  if hh<max(6,h//5) or hh>h*.97 or ww>hh*1.75 or area<hh: continue
  glyphs.append((x,y,ww,hh))
 best=[];bestscore=-1
 for x,y,ww,hh in glyphs:
  row=[g for g in glyphs if .65*hh<=g[3]<=1.45*hh and abs(g[1]+g[3]-y-hh)<=max(4,hh//4)]
  score=sum(1+.15*g[3]/h for g in row)
  if score>bestscore:bestscore=score;best=row
 if best:
  x=min(g[0] for g in best);y=min(g[1] for g in best);x2=max(g[0]+g[2] for g in best);y2=max(g[1]+g[3] for g in best); pad=max(2,(y2-y)//10)
  f=n.zeros_like(mask);x=max(0,x-pad);y=max(0,y-pad);x2=min(w,x2+pad);y2=min(h,y2+pad);f[y:y2,x:x2]=mask[y:y2,x:x2]
 else:f=mask
 pts=c.findNonZero(f)
 if pts is None:return None
 x,y,w,h=c.boundingRect(pts);return c.copyMakeBorder(255-f[y:y+h,x:x+w],18,18,18,18,c.BORDER_CONSTANT,value=255)

def run(crop,expected,name):
 m=proc(crop);p=str(Path(workdir)/ (name+'.png'));c.imwrite(p,m)
 psm=13 if m.shape[1]-36>2*max(1,m.shape[0]-36) else 7
 import os
 r=subprocess.run(['tesseract',p,'stdout','--psm',str(psm),'--oem','3','-c','tessedit_char_whitelist=0123456789','-c','tessedit_create_tsv=1'],capture_output=True,text=True,env={**os.environ,'OMP_THREAD_LIMIT':'1'})
 parsed=subprocess.run([str(Path(workdir)/'parser'),'tsv'],input=r.stdout,capture_output=True,text=True)
 print(name, 'PSM',psm,parsed.stdout.strip(), 'expected',expected)
 assert parsed.returncode==0 and parsed.stdout.split()[0]==expected
with TemporaryDirectory(prefix='melati-single-ocr-') as workdir:
 subprocess.run(['g++','-std=c++20','-O2',str(ROOT/'resource_consensus_tests.cpp'),'-o',str(Path(workdir)/'parser')],check=True)
 run(c.imread(str(ROOT/'fixtures/resource_home_gold_19000000.png')),'19000000','home_gold')
 run(c.imread(str(ROOT/'fixtures/resource_home_elixir_18931000.png')),'18931000','home_elixir')
 for text in ['392968','4878082','4878087','0','12500000','875531554']:
  rng=n.random.default_rng(34); bg=rng.integers(25,140,(43,180,3),dtype=n.uint8);bg=c.GaussianBlur(bg,(7,7),0);c.putText(bg,text,(8,29),c.FONT_HERSHEY_SIMPLEX,.8,(0,0,0),5,c.LINE_AA);c.putText(bg,text,(8,29),c.FONT_HERSHEY_SIMPLEX,.8,(255,255,255),2,c.LINE_AA);run(bg,text,'synthetic_'+text)
