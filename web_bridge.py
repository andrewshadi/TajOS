#!/usr/bin/env python3
"""Optional loopback-only HTTPS text gateway for TajWeb. No logins or cookies.
TLS and certificate checking happen on the host, not inside TajOS.
"""
import argparse
import html
import http.client
import ipaddress
import socket
import signal
import ssl
import sys
from html.parser import HTMLParser
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import urlsplit, urljoin

PORT = 8765
visual = None

def visual_action(action):
    global visual
    if visual is None:
        from visual_bridge import VisualBrowser
        visual = VisualBrowser(public_target)
    return visual.action(action)
MAX_READ = 256 * 1024


def public_target(url):
    p = urlsplit(url)
    if p.scheme not in ('http', 'https') or not p.hostname or p.username is not None or p.password is not None:
        raise ValueError('Only public HTTP/HTTPS pages without credentials are supported.')
    port = 443 if p.scheme == 'https' else 80
    if p.port not in (None, port):
        raise ValueError('Only standard web ports are allowed.')
    host = p.hostname.encode('idna').decode('ascii')
    ips = list(dict.fromkeys(x[4][0] for x in socket.getaddrinfo(host, port, type=socket.SOCK_STREAM)))
    if not ips or any(not ipaddress.ip_address(ip).is_global or ipaddress.ip_address(ip).is_multicast for ip in ips):
        raise ValueError('Private, local and special-use network addresses are blocked.')
    return p, host, port, ips


def fetch(url):
    for _ in range(5):
        p, host, port, ips = public_target(url)
        if p.scheme != 'https':
            raise ValueError('HTTPS gateway does not downgrade to unencrypted HTTP.')
        conn = http.client.HTTPSConnection(host, port, timeout=4, context=ssl.create_default_context())
        # Pin the validated address to avoid a second DNS lookup, retaining TLS SNI and cert checks.
        conn._create_connection = lambda _addr, timeout, source_address=None: socket.create_connection((ips[0], port), timeout, source_address)
        try:
            path = p.path or '/'
            if p.query:
                path += '?' + p.query
            conn.request('GET', path, headers={'User-Agent': 'TajWeb/1.0 text gateway', 'Accept': 'text/html,text/plain', 'Accept-Encoding': 'identity', 'Connection': 'close'})
            r = conn.getresponse()
            if r.status in (301, 302, 303, 307, 308) and r.getheader('Location'):
                url = urljoin(url, r.getheader('Location'))
                continue
            mime = r.headers.get_content_type()
            if mime not in ('text/html', 'text/plain', 'application/xhtml+xml'):
                raise ValueError('This browser displays text pages only.')
            if r.getheader('Content-Encoding', 'identity').lower() != 'identity':
                raise ValueError('Compressed page not supported.')
            raw = r.read(MAX_READ)
            charset = r.headers.get_content_charset() or 'utf-8'
            try:
                content = raw.decode(charset, 'replace')
            except LookupError:
                content = raw.decode('utf-8', 'replace')
            return url, mime, content, r.status
        finally:
            conn.close()
    raise ValueError('Too many redirects.')


class TextPage(HTMLParser):
    def __init__(self, base):
        super().__init__(convert_charrefs=True)
        self.base, self.text, self.links, self.hidden = base, [], [], []

    def handle_starttag(self, tag, attrs):
        if tag in ('script', 'style', 'head', 'noscript', 'svg'):
            self.hidden.append(tag)
        if self.hidden:
            return
        if tag in ('p', 'br', 'div', 'li', 'h1', 'h2', 'h3', 'tr', 'section', 'article'):
            self.text.append('\n')
        if tag == 'a':
            href = dict(attrs).get('href') or ''
            try:
                u = urljoin(self.base, href).split('#', 1)[0]
                p = urlsplit(u)
                if href and not href.startswith('#') and p.scheme in ('http', 'https') and p.hostname and p.username is None and len(u) < 128 and u.isascii() and not any(c.isspace() for c in u) and u not in self.links and len(self.links) < 12:
                    self.links.append(u)
            except ValueError:
                pass

    def handle_endtag(self, tag):
        if self.hidden and self.hidden[-1] == tag:
            self.hidden.pop()
        if not self.hidden and tag in ('p', 'div', 'li', 'h1', 'h2', 'h3', 'tr'):
            self.text.append('\n')

    def handle_data(self, data):
        if not self.hidden:
            self.text.append(' '.join(data.split()))
            self.text.append(' ')


def render(url, mime, content, status):
    p = TextPage(url)
    if mime != 'text/plain':
        p.feed(content)
        body = ''.join(p.text)
    else:
        body = content
    body = body.encode('ascii', 'replace').decode('ascii')
    # Keep the entire response within the guest's 8192 byte buffer, including links.
    escaped = html.escape(body[:2500], quote=False)[:3800]
    lines = '<br>'.join(escaped.splitlines())
    links = ''.join('<a href="%s">link</a><br>' % x.replace('"', '%22').replace('<', '%3C').replace('>', '%3E') for x in p.links)
    result = '<html><body><p>Host HTTPS / status %s</p><p>%s</p>%s<p>%s</p></body></html>' % (status, html.escape(url[:127]), lines[:4200], links)
    return result.encode('ascii', 'replace')


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == '/health':
            return self.reply(b'TAJWEB READY', 'text/plain')
        if self.path.startswith('/view/') and len(self.path) <= 160:
            try:
                return self.reply(visual_action(self.path[6:]), 'application/x-tajview')
            except Exception as exc:
                msg = ('Visual mode unavailable: ' + str(exc).splitlines()[0] + '\nUse Text to switch modes. Install Chromium and run setup-visual.sh.')[:420]
                return self.reply(msg.encode('ascii', 'replace'), 'text/plain', 502)
        if not self.path.startswith('/fetch/') or len(self.path) > 160:
            return self.reply(b'Invalid request.', 'text/plain', 400)
        try:
            url, mime, content, status = fetch(self.path[7:])
            self.reply(render(url, mime, content, status), 'text/html')
        except Exception as exc:
            msg = ('HTTPS gateway error: ' + str(exc))[:300].encode('ascii', 'replace')
            self.reply(msg, 'text/plain', 502)

    def reply(self, data, mime, status=200):
        self.send_response(status)
        self.send_header('Content-Type', mime)
        self.send_header('Content-Length', str(len(data)))
        self.end_headers()
        try:
            self.wfile.write(data)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def log_message(self, *_):
        pass  # avoid writing browsing URLs to logs


def main():
    argparse.ArgumentParser(description=__doc__).parse_args()
    def stop(*_):
        raise KeyboardInterrupt
    signal.signal(signal.SIGTERM, stop)
    with HTTPServer(('127.0.0.1', PORT), Handler) as server:
        print(f'TajWeb HTTPS helper listening on 127.0.0.1:{PORT}', flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
        finally:
            if visual is not None:
                visual.close()


if __name__ == '__main__':
    main()
