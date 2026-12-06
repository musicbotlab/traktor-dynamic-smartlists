from pathlib import Path
import re,struct
root=Path(__file__).resolve().parent.parent
b=bytes(map(int,re.search(r'\{(.*)\}',(root/'src/advanced_native_form.h').read_text(encoding='utf-8')).group(1).split(',')))
u=lambda n:struct.pack('<I',n)
starts=[]
for i in range(len(b)-30):
    if b[i:i+4]==u(1):
        n=struct.unpack_from('<I',b,i+8)[0]
        if n<=12 and b[i+12:i+12+n] in [b'Label',b'Switch',b'ButtonMenu',b'TextEdit']:starts.append((i,struct.unpack_from('<I',b,i+4)[0]))
templates={ident:b[a:starts[j+1][0] if j+1<len(starts) else len(b)] for j,(a,ident) in enumerate(starts)}
def record(template,ident,rect,old=None,text=None):
    data=bytearray(templates[template]);struct.pack_into('<I',data,4,ident);p=8
    for _ in range(2):n=struct.unpack_from('<I',data,p)[0];p+=4+n
    assert struct.unpack_from('<I',data,p)[0]==7
    struct.pack_into('<4i',data,p+4,*rect)
    if old is not None:
        token=u(len(old))+old.encode();assert token in data;data=data.replace(token,u(len(text))+text.encode())
    return data
# Horizontal Selector/Slider resource record from the verified build.
slider=bytearray.fromhex('010000008c0000000800000053656c6563746f7206000000536c69646572070000006e00000024000000ed00000034000000011100000001000000000000000c000000010000006b0000000100000003000000404040ff010000006b0000000000000000007f43ff0000000101000000000000ec51383e08000000020000000200000000cdcc4c3e0000004302000000')
struct.pack_into('<I',slider,4,0x5a0a)
struct.pack_into('<4i',slider,34,132,0,291,16)
struct.pack_into('<fI',slider,99,1.0,250)
rows=[('Label',record(402,0x5a04,(0,0,126,16),'BPM','Window scaling')),
      ('Menu',record(502,0x5a05,(132,0,351,16))),
      ('Custom',record(102,0x5a06,(286,0,343,22))),
      ('Apply',record(11,0x5a07,(364,0,443,16),'Cancel','Apply')),
      ('Percent',record(402,0x5a08,(346,0,360,16),'BPM','%')),
      ('MenuTextLabel',record(402,0x5a09,(0,0,126,16),'BPM','Menu text size')),
      ('TextSlider',slider),
      ('TextPercent',record(402,0x5a0b,(300,0,351,16),'BPM','100%')),
      ('FavoritesGrid',record(502,0x5a0c,(353,63,418,79)))]
(root/'src/scale_preferences_control.h').write_text(''.join('static const unsigned char scalePreferences'+name+'Data[]={'+','.join(map(str,data))+'};\n' for name,data in rows),encoding='utf-8',newline='\n')
print(f'Generated {len(rows)} inline native preference controls')
