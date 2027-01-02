"""Regenerate the embedded artwork from the site's original scene, with librsvg and Pillow."""
from pathlib import Path
import base64, ctypes as C, math, os, zlib
from PIL import Image
os.chdir(Path(__file__).parent)
lib=C.CDLL("librsvg-2.so.2")
def fn(name,result,*args):
    f=getattr(lib,name)
    f.restype=result
    f.argtypes=args
    return f
ptr=C.c_void_p
load=fn("rsvg_handle_new_from_data",ptr,C.c_char_p,C.c_size_t,ptr)
pixbuf=fn("rsvg_handle_get_pixbuf",ptr,ptr)
pixels=fn("gdk_pixbuf_get_pixels",ptr,ptr)
release=fn("g_object_unref",None,ptr)
def render(body,box,w,h):
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*2}" height="{h*2}" viewBox="{box}">{body}</svg>'.encode()
    src=load(svg,len(svg),None)
    assert src
    buf=pixbuf(src)
    img=Image.frombytes("RGBA",(2*w,2*h),C.string_at(pixels(buf),w*h*16))
    release(buf)
    release(src)
    return img.resize((w,h),Image.Resampling.LANCZOS)
s=Path("scene.svg").read_text()
s=s[s.index('<defs>'):s.index('</svg>')]
a=s.index('<g class="nightOnly walker"')
b=s.index('<g fill="#131b30"')
actor=s[s.index('<g class="stride far">'):b].split('</g></g></g></g>\n</g>')[0]
# Background is indexed; the walker is drawn on the ridge, with its feet behind the shoreline.
scene=s[:a]+s[b:]
scene=scene[:scene.index('<path d="M0 0h1240v300H0z" fill="url(#veil)"')]
def background(day):
    sky=scene.replace('class="'+('nightOnly' if day else 'dayOnly')+'"','display="none"')
    for key,value in zip(['var(--base)','var(--horizon)','var(--shade)','currentColor'],
        ['#1a1725','#b66049','#eea15f','#ffdc94'] if day else ['#090e19','#2f3e90','#7791ce','#a1c9ff']):
        sky=sky.replace(key,value)
    return render(sky,'216 0 1024 300',576,169).convert('RGB')
def interp(t,points):
    for (a,v),(b,w) in zip(points,points[1:]):
        if t<=b:return v+(w-v)*(t-a)/(b-a)
def pose(n):
    t=n/48
    body=actor
    for side,u in [('near',t),('far',(t+.5)%1)]:
        angle=interp(u,[(0,-8),(.5,8),(.72,-5),(.9,-10),(1,-8)])
        lift=interp(u,[(0,0),(.5,0),(.72,-13),(.9,-6),(1,0)])
        bend=interp(u,[(0,0),(.5,0),(.7,22),(1,0)])
        body=body.replace(f'class="stride {side}"',f'transform="translate(0 {lift}) rotate({angle})"')
        body=body.replace('class="shin"',f'transform="rotate({bend})"',1)
    weight=(1-math.cos(t*4*math.pi))/2
    body=body.replace('class="torso"',f'transform="translate(0 {weight*9}) rotate({weight*1.6})"')
    for part,k in [('reach',-5),('cannon',5)]:
        body=body.replace(f'class="{part}"',f'transform="rotate({k*math.cos(t*2*math.pi)})"')
    return render(body,'-320 -320 640 640',64,64).getchannel('A')
data=bytearray()
for day in [True,False]:
    im=background(day)
    q=im.quantize(256,dither=Image.Dither.NONE)
    data.extend(q.getpalette())
    data.extend(q.tobytes())

for i in range(48):
    mask=pose(i)
    for y in range(64):
        row=mask.crop((0,y,64,y+1))
        box=row.getbbox()
        left,right=(box[0],box[2]) if box else (0,0)
        data.extend((left,right-left))
        data.extend(row.tobytes()[left:right])

print(len(data))
Path('scene.b64').write_bytes(base64.encodebytes(zlib.compress(data,9)))
