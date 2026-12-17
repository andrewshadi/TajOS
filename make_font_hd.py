"""Regenerate the bundled DejaVu Sans Mono raster. See FONT-LICENSE."""
from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
font=ImageFont.truetype("DejaVuSansMono.ttf",18)
with Path("font_hd.h").open("w") as out:
    print("/* DejaVu Sans Mono - see FONT-LICENSE and make_font_hd.py */",file=out)
    print("static const unsigned char hd_font[95][240]={",file=out)
    for c in range(32,127):
        im=Image.new("L",(12,20))
        ImageDraw.Draw(im).text((0,15),chr(c),font=font,fill=255,anchor="ls")
        print("{"+",".join(map(str,im.tobytes()))+"},",file=out)
    print("};",file=out)
