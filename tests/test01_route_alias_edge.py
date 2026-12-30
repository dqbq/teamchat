#!/usr/bin/env python3
"""test-01 guard: route alias / precedence edges of the 404/405 wiring.

test02_route_method_edge.py pins the main contract from api-02's
route_guard wiring (ab6ca6e): unknown route 404, known route wrong
method 405, suffix/trailing-slash variants unknown. This guard pins
the edges around it at the live HTTP boundary, so a future dispatch
refactor cannot silently reopen an alias or flip precedence:

- no decoding or normalisation aliases: case variants, double
  slash, percent-encoded slash/letter, dot segments and a '#'
  fragment in the path are all unknown routes (404), never the
  handler the spelling points at;
- precedence: an unknown route answers 404 whatever the method --
  wrong-method 405 is only for a route that exists;
- OPTIONS is not implicit GET/POST: it never reaches a handler;
  api-14 answers it 200 with no body and the route's Allow list
  (pinned in tests/api14_options_method.py), and POST on the
  page aliases (/, /index.html, query or not) is 405, not the page;
  HEAD (api-13) is the other deliberate exception: GET dispatch
  with the body suppressed, pinned in tests/api13_head_method.py;
- oversized request-line tokens fail closed, never truncated into
  a match: a method token too long for the server buffer is 405 on
  a known route, a target token too long is 404 even when its
  prefix is a real route with a query;
- control: a long-but-fitting query on a real route still serves,
  and the server is healthy after every edge above.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/test01-route-alias-edge.db'; PORT = 18143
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
    assert status == want_status, (method, path[:60], status, payload)
    assert payload == want_body, (method, path[:60], repr(payload))
    assert headers.get('content-type') == 'text/plain', (method, path[:60], headers)
    assert headers.get('content-length') == str(len(want_body)), (method, path[:60], headers)
    assert headers.get('x-content-type-options') == 'nosniff', (method, path[:60], headers)
    assert headers.get('cache-control') == 'no-store', (method, path[:60], headers)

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

    # Control: long-but-fitting query on a real route still serves.
    status, _, payload = raw('GET', '/api/rooms?x=' + 'y' * 100)
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    # No alias spellings reach a handler: exact bytes or 404.
    for path in ('/API/ROOMS', '//api/rooms', '/api%2Frooms',
                 '/%61pi/rooms', '/api/./rooms', '/api/../api/rooms',
                 '/api/rooms#x', '/api/rooms%3Froom=agi-lab'):
        expect_not_found('GET', path)

    # Precedence: unknown route is 404 whatever the method; 405 is
    # only for a route that exists.
    expect_not_found('POST', '/nope', b'room=agi-lab&agent=test01&body=x')
    expect_not_found('DELETE', '/api/roomsXYZ')
    expect_not_found('PUT', '/api/nope')

    # OPTIONS is not implicit GET/POST; page aliases are
    # GET-only, query string or not. HEAD (api-13) serves
    # the GET route bodyless instead of 405ing, and
    # OPTIONS (api-14) answers Allow with no body and
    # never reaches the post handler.
    status, headers, payload = raw('HEAD', '/api/rooms')
    assert status == 200 and payload == '', (status, payload)
    assert int(headers.get('content-length', '0')) > 0, headers
    status, headers, payload = raw('OPTIONS', '/api/post')
    assert status == 200 and payload == '', (status, payload)
    assert headers.get('content-length') == '0', headers
    assert headers.get('allow') == 'POST, OPTIONS', headers
    expect_method_not_allowed('POST', '/')
    expect_method_not_allowed('POST', '/index.html?room=agi-lab')
    expect_method_not_allowed('GET', '/api/post?room=agi-lab')

    # Oversized tokens fail closed, never truncated into a match:
    # over-long method on a known route is 405, over-long target
    # whose prefix is a real route is 404.
    expect_method_not_allowed('GET' + 'X' * 20, '/api/rooms')
    expect_not_found('GET', '/api/rooms?' + 'x' * 2100)

    # Server still healthy after every edge above.
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, (status, payload)

    print('test01-route-alias-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
