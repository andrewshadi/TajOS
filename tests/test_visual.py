import os, sys, io
from pathlib import Path
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from PIL import Image
import visual_bridge as v

def unpack(p):
    assert p[:4]==b'TV01'; i=5+p[4]; out=bytearray()
    while i<len(p):
        c=p[i];i+=1
        if c<128: out.extend(p[i:i+c+1]);i+=c+1
        else: out.extend([p[i]]*(c-127));i+=1
    assert len(out)==v.VW*v.VH and all(20<=x<=235 for x in out)
    return out

def validator(url):
    assert url.startswith('https://fixture.example/')
    return None

def fake_resource(self,url):
    validator(url)
    if url.endswith('/logo.png'):
        im=Image.new('RGB',(150,100),(0,153,204)); b=io.BytesIO();im.save(b,format='PNG');return 200,{'content-type':'image/png'},b.getvalue()
    if url.endswith('/style.css'):
        return 200,{'content-type':'text/css'},b'body{font-family:sans-serif;margin:0;background:#eef2f6;color:#172b4d}header{background:#18365a;color:white;padding:28px 40px;font-size:24px;font-weight:bold}main{padding:30px 40px}h1{font-size:42px}a{display:inline-block;background:#0678ac;color:white;padding:14px 20px;text-decoration:none;border-radius:6px}article{margin-top:28px;background:white;padding:20px;border-radius:10px}img{float:right;margin-left:25px}'
    if url.endswith('/next'):
        return 200,{'content-type':'text/html'},b'<html><body style="background:#00ff00"><h1>Second page</h1></body></html>'
    return 200,{'content-type':'text/html'},b'''<!doctype html><html><head><link rel="stylesheet" href="/style.css"></head><body><header>TajWeb &nbsp; / &nbsp; Browser rendering test</header><main><h1>The web, in color.</h1><p>This is a local HTML fixture rendered by Chromium.</p><a href="/next">Open next page</a><article><img src="/logo.png"><h2>Real page layout</h2><p>Styles, a PNG image, headings and clickable links.</p></article><div style="height:700px"></div><p>End of page</p></main></body></html>'''
# Controlled local HTML fixture, no remote navigation. Production keeps sandbox enabled.
import base64
b=v.VisualBrowser(validator,sandbox=os.geteuid()!=0)
try:
    _,_,img=fake_resource(b,'https://fixture.example/logo.png')
    _,_,css=fake_resource(b,'https://fixture.example/style.css')
    _,_,html=fake_resource(b,'https://fixture.example/')
    html=html.replace(b'<link rel="stylesheet" href="/style.css">',b'<style>'+css+b'</style>').replace(b'/logo.png',b'data:image/png;base64,'+base64.b64encode(img))
    b.page.set_content(html.decode())
    data=v.encode_view(b.page.screenshot(), 'https://fixture.example/')
    px=unpack(data); assert len(set(px))>10
    assert 20+0*36+3*6+4 in px, 'PNG color missing'
    assert len(data)<262144
    Path('visual-fixture.bin').write_bytes(data)
    b.page.screenshot(path='visual-host-fixture.png')
    box=b.page.locator('a').bounding_box(); x=int((box['x']+box['width']/2)*v.VW/v.CW);y=int((box['y']+box['height']/2)*v.VH/v.CH)
    href=b.page.evaluate('([x,y]) => document.elementFromPoint(x,y)?.closest("a[href]")?.getAttribute("href")', [x*v.CW/v.VW,y*v.CH/v.VH]);assert href=='/next'
    b.page.evaluate('window.scrollBy(0,450)');assert unpack(v.encode_view(b.page.screenshot(),'https://fixture.example/'))!=px
    print('PASS: local Chromium CSS, embedded PNG, viewport compression, scroll and link hit-testing; live navigation untested')
finally: b.close()
