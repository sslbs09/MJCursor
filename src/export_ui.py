from pathlib import Path
import struct
from PIL import Image
root=Path(__file__).resolve().parents[1]
for name in ['zh','en','duo','speech','terrace','terrace-en','dj','dancer','scout','import','import-en','bound','exchange','exchange-en','guest-laugh','mapped']:
 if not (root/'temp'/(name+'.raw')).is_file():continue
 data=(root/'temp'/(name+'.raw')).read_bytes()
 w,h=struct.unpack_from('ii',data)
 im=Image.frombytes('RGB',(w,h),data[8:],'raw','BGRX')
 im.save(root/'art'/(name+'.png'))
