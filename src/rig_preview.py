"""Offline exercise of real GLB upload, pose, effects and two-slot composition."""
from pathlib import Path
import subprocess as sp
import struct,sys
from PIL import Image
root=Path(__file__).resolve().parents[1]
def start(name,check=False):
    return sp.Popen([root/'temp/rig_check.exe',root/'temp'/name]+(['test'] if check else []),stdin=sp.PIPE,stdout=sp.PIPE,stderr=sp.PIPE)
def frame(proc,n,sc,t,actor=2,other=0,check=False):
    proc.stdin.write(f'{n} {sc} {actor} {other} {t:.6f}\n'.encode())
    if check:return
    proc.stdin.flush()
    meta=proc.stdout.read(16)
    if len(meta)!=16:raise RuntimeError(proc.stderr.read().decode())
    w,h,x,y=struct.unpack('4i',meta)
    return Image.frombytes('RGBa',(w,h),proc.stdout.read(w*h*4),'raw','BGRa').convert('RGBA')
def stop(proc):
    proc.stdin.close()
    status=proc.wait()
    print(proc.stderr.read().decode(),flush=True)
    return status
def render(name):
    proc=start(name)
    sheet=Image.new('RGB',(1152,864),(47,56,68))
    for j,(sc,t) in enumerate([(-1,0),(-1,.73),(0,.4),(-11,1.52),(-14,1.52),(-13,.4),(-2,1.7),(-3,.8),(1,1.4),(5,2.12)]):
        im=frame(proc,288,sc,t)
        if sc>0:im.thumbnail((572,280))
        x=(j%4)*288+144 if j<8 else (j-8)*576+288
        y=144+(j//4)*288
        sheet.paste(im,(x-im.width//2,y-im.height//2),im)
    sheet.save(root/'art'/('check-'+name+'.png'))
    stop(proc)
def tests(name):
    proc=start(name,True)
    for driver in [1,2,5,6]:
        for size in [48,96,320]:
            for act,length in enumerate([3,1.87,3.24,1.59,1.35,3.26,5.25,1.54,3.45,2.32,1.66,2.26,0,1.18,3.88]):
                for k in range(round(12*length)):frame(proc,size,-act,k/12,driver,0,True)
            for other in range(7):
                for sc,limit in [(1,5.94),(5,5.95)]+([(2,6.37)] if {driver,other}=={1,2} else []):
                    for k in range(round(8*limit)):frame(proc,size,sc,k/8,driver,other,True)
    return stop(proc)
def movie():
    p=start("星航员.glb")
    w,h,fps=928,504,30
    out=sp.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}','-r',str(fps),'-i','pipe:0','-an','-vcodec','libx264','-pix_fmt','yuv420p','-crf','15','-preset','fast','-movflags','+faststart',root/'art/AutoRig.mp4'],stdin=sp.PIPE)
    for a,d,other in [(-1,1.87,0),(0,2,0),(-11,2.26,0),(1,5.94,0),(5,5.95,0),(2,6.37,1)]:
        for j in range(round(fps*d)):
            im=frame(p,320 if a>0 else 440,a,j/fps,2,other)
            scene=Image.new('RGB',(w,h),(42,51,67))
            scene.paste(im,((w-im.width)//2,(h-im.height)//2),im)
            out.stdin.write(scene.tobytes())
    out.stdin.close()
    assert stop(p)==out.wait()==0
if __name__=='__main__':
    models=['星航员.glb','星航员-已绑骨.glb','pose-a.glb']
    if 'check' in sys.argv:sys.exit(max(tests(name) for name in models))
    elif 'movie' in sys.argv:movie()
    else:
        for m in models:render(m)
