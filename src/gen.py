import subprocess, io
from PIL import Image, ImageDraw, ImageFont
def arr(f,name,data):
    f.write("static const unsigned char %s[]={%s};\n"%(name,",".join(map(str,data))))
with open("assets.h","w") as f:
    for n in "terminal install settings wifi code power browser driver".split():
        png=subprocess.check_output(["rsvg-convert","-w","72","-h","72","icons/%s.svg"%n])
        arr(f,"ic_"+n,Image.open(io.BytesIO(png)).convert("RGBA").tobytes())
    font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",16)
    chars=[chr(c) for c in range(32,127)]+[chr(c) for c in range(0x410,0x450)]+list("Ёё—")
    data=bytearray()
    for ch in chars:
        im=Image.new("L",(10,20),0); ImageDraw.Draw(im).text((0,1),ch,font=font,fill=255); data+=im.tobytes()
    f.write("#define NG %d\nstatic const int glyph_cp[]={%s};\n"%(len(chars),",".join(str(ord(c)) for c in chars)))
    arr(f,"glyphs",data)
Image.open("wallpaper.png").convert("RGB").save("wall.ppm")
