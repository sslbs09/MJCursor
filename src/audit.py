import numpy as np,subprocess as sp,struct,sys
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
class Replay:
 def __init__(self,old=False,stats=False):
  self.stats=stats
  self.p=sp.Popen([root/'temp'/('old.exe' if old else 'replay.exe')]+(['stats'] if stats else []),stdin=sp.PIPE,stdout=sp.PIPE)
 def run(self,id,n,frames,mode,speed):
  self.p.stdin.write(f'{id} {n} {frames} {mode} {speed}\n'.encode());self.p.stdin.flush()
  for i in range(frames):
   m=np.frombuffer(self.p.stdout.read(96),'f')
   if len(m)!=24:raise Exception('Renderer exited',self.p.wait())
   w,h=map(int,m[:2]);img=None if self.stats else Image.frombytes('RGBa',(w,h),self.p.stdout.read(w*h*4),'raw','BGRa').convert('RGBA')
   yield m,img
 def close(self):
  self.p.stdin.close();assert self.p.wait()==0
def check(old=False):
 p=Replay(old,True)
 for a in (0,1,2,3,13,23,4,5,6):
  for n,speed in [(96,36),(192,72),(96,160)]:
   arr=np.array([x for x,_ in p.run(a,n,240,0,speed)])
   m=arr[60:];z=m[:,[14,20]];leg=z.argmin(axis=1)[:-1]
   dx=np.diff(m[:,[12,18]],axis=0)[np.arange(len(leg)),leg]
   print(a,n,speed,'local support dx/s',round(np.mean(dx)*60,1),'abs slip',round(np.median(abs(dx*60+speed)),1),'phase/s',round(np.mean(np.diff(np.unwrap(m[:,6])))*60,2),'clip',arr[:,9].max(),flush=True)
 p.close()
if __name__=='__main__':
 old='old' in sys.argv
 check(old)
