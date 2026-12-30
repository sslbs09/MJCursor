from pathlib import Path
from base64 import b64encode
import sys
root=Path(__file__).resolve().parents[1]
dest=Path(sys.argv[1]) if len(sys.argv)>1 else root/'docs'
html=(root/'src'/'guide_template.html').read_text(encoding='utf-8')
for name in ['zh','import','scout','bound','exchange']:
    data=(root/'docs'/'media'/(name+'.png')).read_bytes()
    html=html.replace('@'+name+'@','data:image/png;base64,'+b64encode(data).decode())
(dest/'guide.html').write_text(html,encoding='utf-8')
