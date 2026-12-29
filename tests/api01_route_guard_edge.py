#!/usr/bin/env python3
"""api-01 guard: route_guard query / spelling edges at the HTTP boundary.

test02_route_method_edge.py pins the main 404/405 contract and
test01_route_alias_edge.py pins alias spellings (case, double slash,
percent-encoding, dot segments, fragment), precedence, HEAD/OPTIONS
and oversized tokens. This guard pins the edges neither covers, so a
dispatch refactor cannot silently change them:

- query strings are inert for routing: an empty query, a second '?'
  or a ';' inside the query still serves a known route, while no
  query (empty, doubled, or carrying a real route as its value)
  rescues an unknown route from 404;
- a query never demotes a known route's wrong method to 404:
  405 with a query, and a wrong-method /api/post with a query
  creates no message;
- spellings some frameworks normalise do not reach a handler here:
  semicolon path-params, backslash separators, a percent-NUL suffix
  and raw control bytes in the path are unknown routes (404);
- controls: page aliases with an empty query still serve, and the
  server is healthy after every edge above.

No server/PAGE/golden change: current behaviour pinned as-is.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api01-route-guard-edge.db'; PORT = 18144
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

def raw(method, path, body=b''):
    req = (f'{method} {path} HTTP/1.1\r\nHost: x\r\n'
           f'Content-Length: {len(body)}\r\nConnection: close\r\n\r\n'
           ).encode() + body
    s = socket.create_connection(('127.0.0.1', PORT), timeout=5)
    s.sendall(req)
    out = b''
    while True:
        chunk = s.recv(65536)
        if not chunk:
            break
        out += chunk
    s.close()
    head, _, payload = out.partition(b'\r\n\r\n')
    lines = head.decode('latin-1').split('\r\n')
    status = int(lines[0].split()[1])
    headers = {}
    for line in lines[1:]:
        if ': ' in line:
            k, v = line.split(': ', 1)
            headers[k.lower()] = v
    return status, headers, payload.decode()

def expect_error(method, path, want_status, want_body, body=b''):
    status, headers, payload = raw(method, path, body)
    assert status == want_status, (method, repr(path), status, payload)
    assert payload == want_body, (method, repr(path), repr(payload))
    assert headers.get('content-type') == 'text/plain', (method, repr(path), headers)
    assert headers.get('content-length') == str(len(want_body)), (method, repr(path), headers)
    assert headers.get('x-content-type-options') == 'nosniff', (method, repr(path), headers)
    assert headers.get('cache-control') == 'no-store', (method, repr(path), headers)

def expect_not_found(method, path, body=b''):
    expect_error(method, path, 404, 'not found', body)

def expect_method_not_allowed(method, path, body=b''):
    expect_error(method, path, 405, 'method not allowed', body)

try:
    for _ in range(50):
        try:
            status, _, payload = raw('GET', '/api/rooms')
            if status == 200 and 'agi-lab' in payload:
                break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    # Query is inert on a known route: empty, doubled, ';' inside.
    for path in ('/api/rooms?', '/api/rooms??x=1', '/api/rooms?x=1;y=2'):
        status, _, payload = raw('GET', path)
        assert status == 200 and 'agi-lab' in payload, (path, status, payload)
    for path in ('/?', '/index?'):
        status, headers, payload = raw('GET', path)
        assert status == 200 and '<title>teamchat' in payload, (path, status, payload[:80])
        assert headers.get('content-type') == 'text/html', headers

    # No query rescues an unknown route, even one naming a real route.
    for path in ('/api/nope?', '/api/nope??room=agi-lab',
                 '/api/nope?next=/api/rooms', '/nope?/api/rooms'):
        expect_not_found('GET', path)

    # Framework-style spellings never reach a handler.
    for path in ('/api/rooms;foo', '/api/rooms;', '/api/messages;room=agi-lab',
                 '/api\\rooms', '\\api\\rooms', '/api/rooms%00',
                 '/api/rooms\x7f', '/api/ro\x01oms'):
        expect_not_found('GET', path)

    # A query never demotes wrong-method 405 to 404, and a
    # wrong-method or unknown-route post creates no message.
    expect_method_not_allowed('POST', '/api/rooms?x=1')
    expect_method_not_allowed('DELETE', '/api/agents?x=1')
    expect_method_not_allowed('POST', '/?room=agi-lab')
    expect_method_not_allowed('PUT', '/api/post?room=agi-lab',
                              b'room=agi-lab&agent=api01&body=put-query-must-not-post')
    expect_not_found('POST', '/api/postXYZ?room=agi-lab',
                     b'room=agi-lab&agent=api01&body=unknown-query-must-not-post')
    status, _, payload = raw('GET', '/api/messages?room=agi-lab')
    assert status == 200, (status, payload)
    assert 'put-query-must-not-post' not in payload, payload
    assert 'unknown-query-must-not-post' not in payload, payload

    # Server still healthy after every edge above.
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    print('api01-route-guard-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
