"""Small, looping GitHub previews of the full MP4s."""
import argparse
import subprocess as sp
from pathlib import Path
from showcase import base, root, cmd, clips

ap=argparse.ArgumentParser()
ap.add_argument('--input',type=Path,default=root/'temp'/'videos')
opt=ap.parse_args()
for k,(w,start,length) in enumerate([(720,0,8.87),(450,0,6.8),(450,0,5.4),(450,0,7.9),(450,6.4,7.3)]):
    palette = ('fps=12,scale='+str(w)+':-2:flags=lanczos,split[a][b];'
               '[a]palettegen=max_colors=192:stats_mode=full[p];'
               '[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle')
    dest=base/(clips[k]+'.gif')
    sp.run(cmd+['-ss',str(start),'-t',str(length),'-i',opt.input/(clips[k]+'.mp4'),
           '-filter_complex',palette,'-loop','0',dest],check=True)
    print(dest.name,dest.stat().st_size)
