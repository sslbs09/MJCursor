"""Render the five motion studies with the native offscreen stage. No live input."""
import argparse
import math
import os
import subprocess as sp
import sys
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'src'))
from together import open_stage, frame, close
from audit import Replay

W, H, FPS = 1280, 720, 30
base = root / 'docs' / 'media'
lime, white, gray = '#d2fa80', '#f3f6fc', '#a3b1c4'
titles = ['MJ 的蛛丝', '67 手势', '扎口扎口', '捧腹大笑', '来，诛仙台等你']
labels = ['SWING', 'SIX SEVEN', 'ZHA KOU', 'LAUGH', 'ZHU XIAN TAI']
clips = ['01-mj', '02-67', '03-zakou', '04-laugh', '05-zhuxiantai']
durations = [68 + 68 + 130 + 72, 7*68, 214, 117+178, 452]
cmd = ['ffmpeg','-hide_banner','-loglevel','error','-y']
encode = ['-c:v','libx264','-preset','veryfast','-crf','15','-threads','5','-pix_fmt','yuv420p']
audio = 'volume=-5dB,afade=t=in:st=0:d=0.03,afade=t=out:st=14.87:d=0.17'

@lru_cache(None)
def font(size, family):
    name = dict(b='msyhbd.ttc',r='msyh.ttc',n='bahnschrift.ttf')[family]
    return ImageFont.truetype(str(Path(os.environ['WINDIR']) / 'Fonts' / name),size)

def label(draw,xy,s,size,fill=white,style='b',anchor='lm'):
    draw.text(xy,s,font=font(size,style),fill=fill,anchor=anchor)

def backdrop():
    yy,xx = np.mgrid[:H,:W]
    radius = ((xx-640)/535)**2 + ((yy-374)/372)**2
    b = np.array([13,17,27]) + np.exp(-radius[:,:,None])*np.array([39,53,68])
    b += np.random.default_rng(10).uniform(-.75,.75,(H,W,1))
    return Image.fromarray(b.astype('uint8'))

bg = backdrop()
def plate(k):
    im = bg.copy()
    d = ImageDraw.Draw(im)
    for x,y in [(49,45),(1231,45),(49,623),(1231,623)]:
        d.line((x-6,y,x+6,y),fill='#647588',width=2)
        d.line((x,y-6,x,y+6),fill='#647588',width=2)
    label(d,(77,46),f'0{k+1}  /  05',21,lime,'n')
    label(d,(76,99),titles[k],39)
    label(d,(1205,45),'MJ   /   10',22,white,'n','rm')
    label(d,(1205,81),labels[k],18,gray,'n','rm')
    d.line((70,623,1210,623),'#394354',2)
    return im

def finish(im,f,k,who,how):
    d = ImageDraw.Draw(im)
    d.line((70,623,70+round(1140*(f+1)/durations[k]),623),lime,3)
    label(d,(70,666),who,26,lime)
    label(d,(1210,666),how,25,white,'r','rm')
    return im

def encode_clip(name,images,total,sound=None):
    args = cmd + ['-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(FPS),'-i','pipe:0']
    if sound:
        args += ['-i',sound,'-map','0:v:0','-map','1:a:0','-af',audio,'-c:a','aac','-b:a','192k','-t',f'{total/FPS:.6f}']
    proc = sp.Popen(args+encode+['-map_metadata','-1','-movflags','+faststart',out/(name+'.mp4')], stdin=sp.PIPE)
    count=0
    try:
        for image in images:
            proc.stdin.write(image.tobytes())
            count+=1
    finally:
        proc.stdin.close()
        code=proc.wait()
    if code or count!=total:
        raise RuntimeError((name,code,count,total))
    print(name,count,'frames',flush=True)

def actions(k):
    p = open_stage()
    still = plate(k)
    cast = [(4,'小丑'),(3,'MJ'),(0,'小浣熊'),(1,'灭建国'),(2,'钢铁蛋'),(5,'奇异大专'),(6,'古一')]
    for f in range(durations[k]):
        t = f/FPS
        im = still.copy()
        group,dx,dy = 0,0,0
        if k==1:
            a,who = cast[f//68]
            scene,b,n,t = -11,-1,514,(f%68)/FPS
            group = 4 if a==0 else 0
            how = '小丑单击就会做 67' if a==4 else '原地双击，或在主菜单点「67 手势」'
        elif k==2:
            a,b,n,scene,dy = 0,1,451,3,-26
            who,how = '小浣熊  ×  灭建国','选小浣熊 → 双人互动 → 扎口扎口'
        elif k==3 and f<117:
            a,b,n,scene,group = 3,-1,516,-14,1
            who,how = 'MJ  /  单人','选一位主角 → 捧腹大笑'
        elif k==3:
            a,b,n,scene,t,dy = 3,4,518,5,(f-117)/FPS,-86
            who,how = 'MJ  ×  小丑','双人大笑 → 选一位搭档'
        else:
            a,b,n,scene = 1,0,410,6
            who,how = '灭建国  ×  小浣熊','双人互动 → 来，诛仙台等你'
            if f<140:
                # Let the DJ play a two-shot intro before the complete in-app scene.
                n = 555 if f<65 else 618
                t = .30 + 1.8*(f/65 if f<65 else (f-65)/75)
                dy = 28 if f<65 else 43
                dx = int(54*math.sin(f/140*math.pi))
                who,how = '灭建国  /  开场','展示视频配原声，桌宠内保持无声'
            else:
                t = (f-140)/FPS
        obj,_,_ = frame(p,n,scene,t,a,b,False,group)
        im.paste(obj,((W-obj.width)//2+dx,(H-obj.height)//2+dy),obj)
        # The close-up stage may extend below the frame. Keep the instruction strip clear.
        if k==4:
            yy,xx=np.mgrid[:205,:420]
            for side in (0,1):
                mask=np.clip((196-yy)/70,0,1)*np.clip(((420 if side==0 else 256)-xx)/120,0,1)
                mask=Image.fromarray((mask[:,::-1] if side else mask).__mul__(255).astype('uint8'))
                x=860 if side else 0
                im.paste(still.crop((x,0,x+420,205)),(x,0),mask)
        if k==4 and f<140:
            im.paste(still.crop((0,622,W,H)),(0,622))
        yield finish(im,f,k,who,how)
    if close(p):raise RuntimeError('Stage render failed')

def spider():
    r=Replay()
    still=plate(0)
    f=0
    for actor,n,frames,step,mode,speed,who,how in [
        (23,462,136,2,11,0,'MJ  /  点击','单击一下，趴下吐丝'),
        (13,462,136,2,2,1350,'MJ  /  追赶','加快移动鼠标，MJ 会四肢着地追赶'),
        (3,259,130,1,2,1950,'MJ  /  荡丝   0.5×','打开「MJ 高速荡丝」，快速拉开距离'),
        (13,446,144,2,11,0,'MJ  /  换装','选中 MJ → 换装，试试三套造型')]:
        seq=list(r.run(actor,n,frames,mode,speed))
        centers=np.array([m[4] for m,_ in seq])
        camera=np.convolve(np.pad(centers,12,mode='edge'),np.ones(25)/25,mode='valid')
        top=min(int(m[3])+obj.getbbox()[1] for m,obj in seq)
        bottom=max(int(m[3])+obj.getbbox()[3] for m,obj in seq)
        y0=round((312 if step==1 else 344)-(top+bottom)/2)
        print(who,top+y0,bottom+y0,flush=True)
        if max(m[9] for m,_ in seq)>0:raise RuntimeError('Clipped follower')
        for i in range(0,frames,step):
            m,obj=seq[i]
            im=still.copy()
            d=ImageDraw.Draw(im)
            left=round(637-camera[i])
            for x in range(left%88,1280,88):
                if 72<x<1208:
                    d.line((x,584,x+30,584),'#39485a',2)
                    d.line((x,578,x,584),'#536477',2)
            im.paste(obj,(int(m[2])+left,int(m[3])+y0),obj)
            x=round(2800+max(0,min(i,89)-18)*speed/60)+left
            y=3200+y0
            if 40<x<1240:
                if mode==11 and 12<=i<=25:
                    size=14+(i-12)*2
                    d.ellipse((x-size,y-size,x+size,y+size),outline=lime,width=3)
                points=[(x+a,y+b) for a,b in [(0,0),(0,31),(8,24),(14,37),(20,34),(14,22),(26,22),(0,0)]]
                d.polygon(points,fill=white,outline='#08121f',width=2)
            yield finish(im,f,0,who,how)
            f+=1
        del seq
    r.close()


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('parts',nargs='*',default=['1','2','3','4','5'])
    ap.add_argument('--sound',type=Path,help='Local video or audio for the final chapter only')
    ap.add_argument('--output',type=Path,default=root/'temp'/'videos')
    opt=ap.parse_args()
    out=opt.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    for part in opt.parts:
        k=int(part)-1
        encode_clip(clips[k],spider() if k==0 else actions(k),durations[k],opt.sound if k==4 else None)
