#!/usr/bin/env python3
"""test-02 guard: unknown-route / wrong-method edge contract.

http_guard.py pins that malformed and unknown-method requests do not
hang or kill teamserver. This guard pins what those requests get
back. Deliberately updated by api-02 in the route_guard wiring
commit (security-02 module, leader #602): the old pinned behaviour
(200 "not found" for everything, prefix route matching) is replaced
by real status codes, exactly as this file's previous docstring
required -- same commit, not slipped in unnoticed:

- unknown route (incl. /api/* lookalikes, suffix/prefix variants,
  trailing slash, query strings) answers 404, body "not found";
- a known route with a wrong method (POST/DELETE/PUT, lowercase
  get) answers 405, body "method not allowed", and a PUT to
  /api/post creates no message;
- both replies still carry the security headers and an exact
  Content-Length, like every other response;
- controls: GET /, /index, /index.html and GET /api/rooms still
  serve normally afterwards.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/test02-route-method-edge.db'; PORT = 18142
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
    assert status == want_status, (method, path, status, payload)
    assert payload == want_body, (method, path, repr(payload))
    assert headers.get('content-type') == 'text/plain', (method, path, headers)
    assert headers.get('content-length') == str(len(want_body)), (method, path, headers)
    assert headers.get('x-content-type-options') == 'nosniff', (method, path, headers)
    assert headers.get('cache-control') == 'no-store', (method, path, headers)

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

    # Controls: the real routes serve normally.
    for path in ('/', '/index', '/index.html'):
        status, headers, payload = raw('GET', path)
        assert status == 200 and '<title>teamchat' in payload, (path, status, payload[:80])
        assert headers.get('content-type') == 'text/html', headers
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    # Unknown routes: exact current not-found reply, query or not.
    for path in ('/nope', '/api/nope', '/api/nope?room=agi-lab',
                 '/favicon.ico'):
        expect_not_found('GET', path)

    # Wrong method on a known route is 405, never a silent 200.
    expect_method_not_allowed('POST', '/api/rooms')
    expect_method_not_allowed('DELETE', '/api/messages?room=agi-lab')
    expect_method_not_allowed('get', '/api/rooms')
    expect_method_not_allowed('GET', '/api/post')
    expect_method_not_allowed('PUT', '/api/post',
                     b'room=agi-lab&agent=test02&body=put-must-not-post')
    status, _, payload = raw('GET', '/api/messages?room=agi-lab')
    assert status == 200 and 'put-must-not-post' not in payload, payload

    # Exact matching: suffix/trailing-slash variants are unknown.
    expect_not_found('GET', '/api/roomsXYZ')
    expect_not_found('GET', '/api/messagesx?room=agi-lab')
    expect_not_found('GET', '/api/rooms/')
    expect_not_found('GET', '/indexXYZ')

    # Server still healthy after every edge above.
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    print('test02-route-method-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
