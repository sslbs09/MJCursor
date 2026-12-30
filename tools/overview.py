"""Compose the menu walkthrough and the five native-rendered chapters."""
import argparse
import subprocess as sp
from pathlib import Path

from PIL import Image, ImageDraw
import showcase as show
from showcase import W,H,FPS,bg,base,white,lime,gray,cmd,clips,durations,label,encode_clip

def tour(glb):
    if not glb:
        pages=[
            ('zh','选主角','在左侧点 MJ。','点「换装」切换造型。',(13,280,216,335)),
            ('zh','开启荡丝','右侧打开「MJ 高速荡丝」。','勾选「点击互动」。',(671,402,889,456)),
            ('zh','回到桌面','点「收起到托盘」或按 Esc。','单击托盘图标可返回菜单。',(658,552,898,601))]
    else:
        pages=[
            ('zh','导入 GLB','选择示例「星航员.glb」。','人形模型建议用 A 姿或 T 姿。',(364,15,478,54)),
            ('bound','试试 67','看到「已自动绑骨」后，','点「67 手势」检查双臂。',(246,549,444,601)),
            ('exchange','找个搭档','双人互动 → 来回传球。','点「在桌面播放」再看一次。',(508,102,625,139))]
    for idx,(file,title,row1,row2,rect) in enumerate(pages):
        im=bg.copy()
        d=ImageDraw.Draw(im)
        label(d,(51,72),'MJ  /  10        '+('GLB IMPORT' if glb else 'QUICK START'),25,lime,'n')
        label(d,(51,135),'让自己的模型动起来' if glb else 'MJ 宇宙 · 七人随行',41)
        label(d,(51,306),f'0{idx+1}   /   03',22,lime,'n')
        label(d,(51,362),title,38)
        label(d,(51,434),row1,24,white,'r')
        label(d,(51,479),row2,24,white,'r')
        label(d,(51,630),'完整教程随 Windows 下载包提供' if glb else '解压后双击 MJCursor.exe 打开主菜单',19,gray,'r')
        pic=Image.open(base/(file+'.png')).convert('RGB').resize((768,520),Image.Resampling.LANCZOS)
        im.paste(pic,(467,100))
        x,y,r,b=[round(c*768/918) for c in rect]
        for i in range(90):
            scene=im.copy()
            d=ImageDraw.Draw(scene)
            pad=round(4+14*max(0,1-i/16)**2)
            d.rounded_rectangle((467+x-pad,100+y-pad,467+r+pad,100+b+pad),12,outline=lime,width=3)
            d.line((52,556,379,556),fill='#414f66',width=3)
            d.line((52,556,52+round(327*(idx*90+i+1)/270),556),fill=lime,width=3)
            yield scene

def credits():
    im=bg.copy()
    d=ImageDraw.Draw(im)
    label(d,(640,94),'MJ   /   10      +      THANK YOU',22,lime,'n','mm')
    label(d,(640,175),'希望大家支持原作者',50,white,'b','mm')
    lines=['本项目仅供学习交流，无任何商业用途。','角色模型由本人制作，相关人物设定及版权归原权利人所有。',
           '感谢 Cat Cursor 作者带来的灵感，感谢各开源项目及贡献者的支持。']
    for i,s in enumerate(lines):label(d,(640,277+i*50),s,26,white,'r','mm')
    label(d,(640,468),'「版权啊，我经常去那里，还是那里的会员呢」',32,lime,'b','mm')
    label(d,(640,603),'github.com/sslbs09/MJCursor        /        www.catcursor.space',24,gray,'n','mm')
    for i in range(240):yield im

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--output',type=Path,default=show.root/'temp'/'videos')
    ap.add_argument('--sound',type=Path)
    opt=ap.parse_args()
    show.out=out=opt.output.resolve()
    work=out/'parts'
    work.mkdir(parents=True,exist_ok=True)
    encode_clip('parts/menu',tour(False),270)
    encode_clip('parts/glb',tour(True),270)
    encode_clip('parts/thanks',credits(),240)
    files=['parts/menu']+clips+['parts/glb','parts/thanks']
    # Decode the audio only from the user's local source, once. Videos have identical stream parameters.
    ls=work/'list.txt'
    ls.write_text(''.join("file '../"+name+".mp4'\n" for name in files),encoding='utf8')
    args=cmd+['-f','concat','-safe','0','-i',ls]
    if opt.sound:
        delay=round((270+sum(durations[:-1]))*1000/FPS)
        args+=['-i',opt.sound,'-map','0:v:0','-map','1:a:0','-af',
               f'atrim=0:{durations[-1]/FPS:.7f},asetpts=PTS-STARTPTS,{show.audio},adelay={delay}:all=1,apad',
               '-c:a','aac','-b:a','192k','-shortest']
    else:
        args+=['-map','0:v:0','-an']
    sp.run(args+['-map_metadata','-1','-c:v','copy','-movflags','+faststart',out/'MJCursor-Tour.mp4'],check=True)

if __name__=='__main__':main()
