"""Host-side, read-only Chromium rendering for TajWeb (optional dependencies).
All page requests are intercepted and fetched through a validated, pinned HTTPS
connection. No JS, credentials, forms, downloads, cookies or local destinations.
"""
import http.client
import io
import os
import shutil
import socket
import ssl
import time
from urllib.parse import urlsplit, urljoin

VW, VH = 600, 390
CW, CH = 900, 585
MAX_RESOURCE = 3 * 1024 * 1024


def pack_pixels(pixels):
    """PackBits-style runs: 0..127 literal length+1; 128..255 run length-127."""
    out = bytearray(); i = 0; n = len(pixels)
    while i < n:
        r = 1
        while i+r < n and r < 128 and pixels[i+r] == pixels[i]:
            r += 1
        if r >= 3:
            out.extend((127+r, pixels[i])); i += r; continue
        start = i; i += 1
        while i < n and i-start < 128:
            if i+2 < n and pixels[i] == pixels[i+1] == pixels[i+2]:
                break
            i += 1
        out.append(i-start-1); out.extend(pixels[start:i])
    return bytes(out)


def encode_view(png, url):
    from PIL import Image
    im = Image.open(io.BytesIO(png)).convert('RGB').resize((VW, VH), Image.Resampling.LANCZOS)
    # 6x6x6 fixed RGB palette, shared with guest; 20..235 inclusive.
    pix = bytes(20 + ((r+25)//51)*36 + ((g+25)//51)*6 + (b+25)//51 for r,g,b in im.getdata())
    address = url.encode('ascii', 'ignore')
    if len(address) > 127:
        address = b''
    return b'TV01' + bytes([len(address)]) + address + pack_pixels(pix)


class VisualBrowser:
    def __init__(self, validator, *, sandbox=True):
        from playwright.sync_api import sync_playwright
        self.validator = validator
        self.pw = sync_playwright().start()
        exe = os.environ.get('TAJ_CHROMIUM') or shutil.which('chromium') or shutil.which('chromium-browser') or shutil.which('google-chrome')
        try:
            self.browser = self.pw.chromium.launch(executable_path=exe, headless=True, chromium_sandbox=sandbox, proxy={'server':'http://127.0.0.1:9','bypass':'<-loopback>'}, args=['--disable-background-networking', '--disable-sync', '--disable-extensions', '--no-first-run'])
            self.context = self.browser.new_context(viewport={'width': CW, 'height': CH}, device_scale_factor=1, java_script_enabled=False, accept_downloads=False, service_workers='block')
            self.context.route('**/*', self.route)
            self.page = self.context.new_page()
            self.page.set_default_timeout(6000)
            self.deadline = 0; self.requests = 0; self.initial = None
        except Exception as exc:
            self.pw.stop(); raise

    def close(self):
        self.browser.close(); self.pw.stop()

    def get_resource(self, url):
        p, host, port, ips = self.validator(url)
        if p.scheme != 'https':
            raise ValueError('Visual browsing is HTTPS only.')
        conn = http.client.HTTPSConnection(host, port, timeout=2.5, context=ssl.create_default_context())
        conn._create_connection = lambda _addr, timeout, source_address=None: socket.create_connection((ips[0], port), timeout, source_address)
        try:
            path = p.path or '/'
            if p.query: path += '?' + p.query
            conn.request('GET', path, headers={'User-Agent': 'Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 Chrome/131.0.0.0 Safari/537.36', 'Accept': '*/*', 'Accept-Encoding': 'identity', 'Connection': 'close'})
            r = conn.getresponse()
            if r.getheader('Content-Encoding', 'identity').lower() != 'identity':
                raise ValueError('Unsupported compressed resource')
            headers = {'content-type': r.getheader('Content-Type', 'application/octet-stream')}
            if r.status in (301,302,303,307,308) and r.getheader('Location'):
                target = urljoin(url,r.getheader('Location')); self.validator(target)
                if urlsplit(target).scheme != 'https': raise ValueError('HTTPS downgrade blocked')
                headers['location'] = target; return r.status, headers, b''
            body = r.read(MAX_RESOURCE+1)
            if len(body) > MAX_RESOURCE: raise ValueError('Resource too large')
            return r.status, headers, body
        finally: conn.close()

    def resolve(self, url):
        for _ in range(6):
            if time.monotonic() > self.deadline: raise ValueError('Page resource deadline exceeded')
            status, headers, body = self.get_resource(url)
            if status in (301,302,303,307,308) and headers.get('location'):
                url = headers['location']; continue
            return url, status, headers, body
        raise ValueError('Too many redirects')

    def route(self, route):
        try:
            self.requests += 1
            if time.monotonic() > self.deadline or self.requests > 80 or route.request.method != 'GET' or route.request.resource_type in ('script','websocket','media','eventsource','xhr','fetch'):
                route.abort(); return
            if self.initial and route.request.url == self.initial[0]:
                _, status, headers, body = self.initial; self.initial = None
            else:
                _, status, headers, body = self.resolve(route.request.url)
            route.fulfill(status=status, headers=headers, body=body)
        except Exception as exc:
            try: route.abort()
            except Exception: pass

    def navigate(self, url):
        self.validator(url)
        if urlsplit(url).scheme != 'https': raise ValueError('Visual browsing is HTTPS only.')
        self.initial = self.resolve(url)
        self.page.goto(self.initial[0], wait_until='domcontentloaded', timeout=18000)
        try: self.page.wait_for_load_state('load', timeout=4500)
        except Exception: pass

    def action(self, action):
        self.deadline = time.monotonic()+18; self.requests = 0
        if action.startswith('open/'):
            self.navigate(action[5:])
        elif self.page.url == 'about:blank':
            raise ValueError('Open a page first.')
        elif action in ('up','down'):
            self.page.evaluate('(dy) => window.scrollBy(0, dy)', -450 if action=='up' else 450)
        elif action.startswith('click/'):
            _, x, y = action.split('/'); x,y=int(x),int(y)
            if not (0<=x<VW and 0<=y<VH): raise ValueError('Invalid click')
            href=self.page.evaluate('([x,y]) => document.elementFromPoint(x,y)?.closest("a[href]")?.href || ""', [x*CW/VW,y*CH/VH])
            if href:
                if href.split('#')[0] == self.page.url.split('#')[0] and '#' in href:
                    self.page.evaluate('(id) => document.getElementById(id)?.scrollIntoView()', href.split('#',1)[1])
                else: self.navigate(href)
        else: raise ValueError('Unknown action')
        self.page.wait_for_timeout(150)
        png=self.page.screenshot(timeout=8000, animations='disabled')
        return encode_view(png,self.page.url)
