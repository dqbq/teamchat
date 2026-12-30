#!/usr/bin/env python3
"""api-15 guard: 405 Allow names every valid method.

A 405 used to name only the route's primary method
("Allow: GET" / "Allow: POST") even though a GET route
also serves HEAD (api-13) and OPTIONS (api-14) and the
POST route also serves OPTIONS, while the OPTIONS reply
named them all -- Allow under-reported the valid
methods (RFC 9110 15.5.6). Now both replies take the
full list from src/api/allow_header:

- wrong method on a GET route (page, API, query or
  not) is 405 with exactly one
  "Allow: GET, HEAD, OPTIONS", byte-equal to the Allow
  an OPTIONS on the same route answers;
- wrong method on the POST route is 405 with exactly
  one "Allow: POST, OPTIONS", equal to its OPTIONS
  Allow, and a wrong-method body still lands nothing;
- unknown route stays 404 with no Allow, a served 200
  carries no Allow, and GET/POST still work after.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api15-allow-methods.db'; PORT = 18215
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop('TEAMCHAT_OWNER_TOKEN', None)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)

def raw(method, path, body=b''):
    req = (f'{method} {path} HTTP/1.1\r\nHost: x\r\n'
           f'Content-Length: {len(body)}\r\n'
           f'Connection: close\r\n\r\n').encode() + body
    s = socket.create_connection(('127.0.0.1', PORT),
                                 timeout=5)
    try:
        s.sendall(req)
        out = b''
        while True:
            chunk = s.recv(65536)
            if not chunk:
                break
            out += chunk
    finally:
        s.close()
    head, _, payload = out.partition(b'\r\n\r\n')
    lines = head.decode('latin-1').split('\r\n')
    status = int(lines[0].split()[1])
    headers = {}
    for line in lines[1:]:
        if ': ' in line:
            k, v = line.split(': ', 1)
            headers.setdefault(k.lower(), []).append(v)
    return status, headers, payload.decode()

def expect_405(method, path, want_allow, body=b''):
    status, headers, payload = raw(method, path, body)
    assert status == 405, (method, path, status, payload)
    assert payload == 'method not allowed', \
        (method, path, payload)
    assert headers.get('allow') == [want_allow], \
        (method, path, headers)
    # The 405 list is the OPTIONS list for this route:
    # one Allow truth, never two spellings of it.
    ostatus, oheaders, opayload = raw('OPTIONS', path)
    assert ostatus == 200 and opayload == '', \
        (path, ostatus, opayload)
    assert oheaders.get('allow') == [want_allow], \
        (path, oheaders)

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

    # GET routes: full list, page and API, query or not.
    expect_405('DELETE', '/', 'GET, HEAD, OPTIONS')
    expect_405('POST', '/index.html', 'GET, HEAD, OPTIONS')
    expect_405('PUT', '/api/rooms', 'GET, HEAD, OPTIONS')
    expect_405('DELETE', '/api/messages?room=agi-lab',
               'GET, HEAD, OPTIONS')
    expect_405('PATCH', '/api/tasks?room=agi-lab',
               'GET, HEAD, OPTIONS')

    # POST route: itself plus OPTIONS; a wrong-method
    # form body still creates no message.
    expect_405('GET', '/api/post', 'POST, OPTIONS')
    expect_405('PUT', '/api/post', 'POST, OPTIONS',
               b'room=agi-lab&agent=api15'
               b'&body=allow-must-not-post')
    status, headers, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, (status, payload)
    assert 'allow-must-not-post' not in payload, payload
    assert 'allow' not in headers, headers

    # Unknown route: 404, no Allow, whatever the method.
    for method in ('GET', 'DELETE', 'OPTIONS'):
        status, headers, payload = raw(method, '/nope')
        assert status == 404 and payload == 'not found', \
            (method, status, payload)
        assert 'allow' not in headers, (method, headers)

    # A real POST still lands after all the 405s.
    status, _, payload = raw(
        'POST', '/api/post',
        b'room=agi-lab&agent=api15&body=allow-seed')
    assert status == 200, (status, payload)
    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200 and 'allow-seed' in payload, \
        (status, payload)

    print('api15-allow-methods-ok')
finally:
    srv.send_signal(signal.SIGTERM)
