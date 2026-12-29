#!/usr/bin/env python3
"""test-02 guard: unknown-route / wrong-method edge contract.

http_guard.py pins that malformed and unknown-method requests do not
hang or kill teamserver. This guard pins what those requests actually
get back today, so routing drift cannot change it silently:

- unknown route (incl. /api/* lookalikes and query strings) answers
  200 with the exact body "not found" -- NOT 404. That is the current
  behaviour, pinned as-is: a future move to a real 404 must update
  this guard deliberately, in the same commit, not slip in unnoticed;
- the not-found reply still carries the security headers and an exact
  Content-Length, like every other response;
- a wrong method on a known route (POST/DELETE/PUT, lowercase get)
  falls through to the same not-found reply, and a PUT to /api/post
  creates no message;
- route matching is by prefix today: GET /api/roomsXYZ serves the
  rooms list. Pinned as-is for the same reason as above;
- controls: GET / and GET /api/rooms still serve normally afterwards.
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

def expect_not_found(method, path, body=b''):
    status, headers, payload = raw(method, path, body)
    assert status == 200, (method, path, status, payload)
    assert payload == 'not found', (method, path, repr(payload))
    assert headers.get('content-type') == 'text/plain', (method, path, headers)
    assert headers.get('content-length') == str(len('not found')), (method, path, headers)
    assert headers.get('x-content-type-options') == 'nosniff', (method, path, headers)
    assert headers.get('cache-control') == 'no-store', (method, path, headers)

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
    status, headers, payload = raw('GET', '/')
    assert status == 200 and '<title>teamchat' in payload, (status, payload[:80])
    assert headers.get('content-type') == 'text/html', headers
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    # Unknown routes: exact current not-found reply, query or not.
    for path in ('/nope', '/api/nope', '/api/nope?room=agi-lab',
                 '/favicon.ico'):
        expect_not_found('GET', path)

    # Wrong method on known routes falls through to not-found.
    expect_not_found('POST', '/api/rooms')
    expect_not_found('DELETE', '/api/messages?room=agi-lab')
    expect_not_found('get', '/api/rooms')
    expect_not_found('PUT', '/api/post',
                     b'room=agi-lab&agent=test02&body=put-must-not-post')
    status, _, payload = raw('GET', '/api/messages?room=agi-lab')
    assert status == 200 and 'put-must-not-post' not in payload, payload

    # Prefix matching today: suffix after a known route still serves it.
    status, _, payload = raw('GET', '/api/roomsXYZ')
    assert status == 200 and 'agi-lab' in payload, (status, payload)
    status, _, payload = raw('GET', '/api/messagesx?room=agi-lab')
    assert status == 200 and payload != 'not found', (status, payload)

    # Server still healthy after every edge above.
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    print('test02-route-method-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
