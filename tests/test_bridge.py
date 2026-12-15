import sys
from pathlib import Path
from unittest import mock
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import web_bridge as w

body = w.render('https://example.com/', 'text/html', '<h1>Hello</h1><script>SECRET</script><a href="/next">Next</a>', 200)
assert b'Hello' in body and b'SECRET' not in body and b'https://example.com/next' in body
for url in ['file:///etc/passwd', 'https://u:p@example.com/', 'https://example.com:8080/']:
    try:
        w.public_target(url)
    except ValueError:
        pass
    else:
        raise AssertionError(url)
with mock.patch.object(w.socket, 'getaddrinfo', return_value=[(2, 1, 6, '', ('127.0.0.1', 443))]):
    try:
        w.public_target('https://example.com/')
    except ValueError:
        pass
    else:
        raise AssertionError('private address allowed')
with mock.patch.object(w.socket, 'getaddrinfo', return_value=[(2, 1, 6, '', ('93.184.216.34', 443))]):
    assert w.public_target('https://example.com/')[3] == ['93.184.216.34']
# HTTP handler integration test uses mocked outbound fetch; actual local socket.
import threading, urllib.request
with mock.patch.object(w, 'fetch', return_value=('https://example.com/', 'text/html', '<h1>Gateway test</h1>', 200)):
    with w.HTTPServer(('127.0.0.1', 0), w.Handler) as server:
        t = threading.Thread(target=server.serve_forever, daemon=True); t.start()
        with urllib.request.urlopen(f'http://127.0.0.1:{server.server_port}/fetch/https://example.com/') as response:
            assert b'Gateway test' in response.read()
        server.shutdown(); t.join()
print('PASS: HTTPS gateway text rendering, links, public destination validation, local HTTP handler (mock outbound TLS)')
