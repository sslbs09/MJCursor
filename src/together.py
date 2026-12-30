from pathlib import Path
import subprocess as sp,sys,struct,itertools
from PIL import Image
root=Path(__file__).resolve().parents[1]
length=[2.92,5.94,6.37,7.14,6.96,5.95,10.4]
pairs=[(1,a,b) for a,b in itertools.combinations(range(7),2)]+[(3,0,1),(2,1,2),(4,3,4),(6,1,0)]+[(5,a,b) for a,b in itertools.combinations(range(7),2)]
def open_stage(check=False):
 return sp.Popen([root/'temp/cast.exe','frames']+(['test'] if check else []),stdin=sp.PIPE,stdout=sp.PIPE)
def frame(proc,n,scene,t,lead=0,other=1,check=False,outfit=0):
 proc.stdin.write(f'{n} {scene} {lead} {other} {outfit} {t:.7f}\n'.encode())
 if check:return
 proc.stdin.flush()
 header=proc.stdout.read(16)
 if len(header)!=16:raise RuntimeError((n,scene,t,lead,other,proc.wait()))
 w,h,x,y=struct.unpack('4i',header)
 return Image.frombytes('RGBa',(w,h),proc.stdout.read(w*h*4),'raw','BGRa').convert('RGBA'),x,y
def close(proc):
 proc.stdin.close()
 return proc.wait()
if __name__=='__main__':
 if 'check' in sys.argv:
  p=open_stage(True)
  for n in (64,96,320):
   for sc,a,b in pairs:
    for j in range(round(30*length[sc])):
     lead,other=(a,b) if n!=96 else (b,a)
     frame(p,n,sc,j/30,lead,other,True)
   for a in range(7):
    for k in range(117):frame(p,n,-14,k/30,a,-1,True)
    for k in range(68):frame(p,n,-11,k/30,a,-1,True)
    durations=[2.92]+([[1.93,.73,1.04,.87],[1.83,1.65,1.26,1.02]][a-3] if a in (3,4) else [1.87,3.24,1.59,1.35,3.26,5.25,1.54,3.45,2.32,1.66])
    for j,d in enumerate(durations):
     for k in range(round(d*30)):frame(p,n,-j,k/30,a,-1,True)
   for look in (1,2):
    for k in range(117):frame(p,n,-14,k/30,3,-1,True,look)
    for k in range(179):frame(p,n,5,k/30,3,4,True,look)
    for k in range(68):frame(p,n,-11,k/30,3,-1,True,look)
    for a,b in [(3,4),(4,3)]:
     for k in range(209):frame(p,n,4,k/30,a,b,True,look)
    for j,d in enumerate([2.92,1.93,.73,1.04,.87]):
     for k in range(round(d*30)):frame(p,n,-j,k/30,3,-1,True,look)
    for k in range(178):frame(p,n,1,k/30,5,3,True,look)
   for a in [0,1]:
    for j,d in enumerate([2.92,1.87,3.24,1.59,1.35,3.26,5.25,1.54,3.45,2.32,1.66,2.26,0,1.18,3.88]):
     for k in range(round(30*d)):frame(p,n,-j,k/30,a,-1,True,3)
    for k in range(215):frame(p,n,3,k/30,a,1-a,True,3)
  sys.exit(close(p))
 p=open_stage()
 for idx,(sc,a,b) in enumerate(pairs+[(4,4,3)]):
  pet,x,y=frame(p,222,sc,{1:1.62,2:3.7,3:1.23,4:4.62,5:2.1,6:5.39}[sc],a,b)
  out=Image.new('RGB',(580,426),'#253249')
  out.paste(pet,(x,y),pet)
  out.save(root/'temp'/f'pair-{idx}.png')
 sys.exit(close(p))
