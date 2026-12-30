#!/usr/bin/env python3
"""api-17 guard: absolute-form targets dispatch.

RFC 9112 3.2.2: a server MUST accept the
absolute-form request target a proxy sends
("GET http://host/api/rooms HTTP/1.1") and use the
Host field for the authority. Only origin-form and
asterisk-form (api-16) were known, so a proxied
request answered 404 for a route that works in
origin-form. Now, after every security guard has
run unchanged:

- absolute-form GET/HEAD/OPTIONS on a known route
  answers exactly as its origin-form spelling,
  query included, scheme case-insensitive, and an
  absent path is the page route;
- absolute-form POST /api/post lands a message, and
  the guards still bite first (a duplicate Host on
  an absolute-form target is still 400, nothing
  lands);
- the authority is dropped, never trusted: a
  different authority with the same Host still
  serves, while userinfo, another scheme, an empty
  authority or a fragment keep today's 404;
- origin-form and OPTIONS * are byte-unchanged.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api17-absolute-form.db'; PORT = 18217
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop('TEAMCHAT_OWNER_TOKEN', None)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)

def raw(method, path, body=b'', extra=b''):
    req = (f'{method} {path} HTTP/1.1\r\nHost: x\r\n'
           f'Content-Length: {len(body)}\r\n'
           f'Connection: close\r\n').encode() + extra \
        + b'\r\n' + body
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

    # Absolute-form GET serves the route, query kept.
    status, _, payload = raw('GET', 'http://x/api/rooms')
    assert status == 200 and 'agi-lab' in payload, \
        (status, payload)
    status, _, payload = raw(
        'GET', 'https://other.example:8443'
               '/api/messages?room=agi-lab')
    assert status == 200, (status, payload)
    # Scheme is case-insensitive; absent path is "/".
    status, _, payload = raw('GET', 'HTTP://x/api/agents')
    assert status == 200 and 'brainGAS' in payload, \
        (status, payload)
    status, headers, payload = raw('GET', 'http://x')
    assert status == 200 and '<title>' in payload, \
        (status, payload[:80])

    # HEAD / OPTIONS / 405 as origin-form.
    status, headers, payload = raw(
        'HEAD', 'http://x/api/rooms')
    assert status == 200 and payload == '', (status, payload)
    assert int(headers['content-length'][0]) > 0, headers
    status, headers, payload = raw(
        'OPTIONS', 'http://x/api/rooms')
    assert status == 200 and payload == '', (status, payload)
    assert headers.get('allow') == \
        ['GET, HEAD, OPTIONS'], headers
    status, headers, payload = raw(
        'DELETE', 'http://x/api/post')
    assert status == 405, status
    assert headers.get('allow') == ['POST, OPTIONS'], headers

    # Absolute-form POST lands; guards bite first.
    status, _, payload = raw(
        'POST', 'http://x/api/post',
        b'room=agi-lab&agent=api17&body=absolute-seed')
    assert status == 200, (status, payload)
    status, _, payload = raw(
        'POST', 'http://x/api/post',
        b'room=agi-lab&agent=api17'
        b'&body=absolute-must-not-post',
        extra=b'Host: y\r\n')
    assert status == 400, status
    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert 'absolute-seed' in payload, payload
    assert 'absolute-must-not-post' not in payload, payload

    # Near misses keep today's 404, no Allow.
    for method, path in (
            ('GET', 'ftp://x/api/rooms'),
            ('GET', 'http://user@x/api/rooms'),
            ('GET', 'http:///api/rooms'),
            ('GET', 'http://x/api/rooms#frag'),
            ('GET', 'http://x/nope')):
        status, headers, payload = raw(method, path)
        assert status == 404, (method, path, status, payload)
        assert payload == 'not found', (method, path, payload)
        assert 'allow' not in headers, (method, path, headers)

    # Origin-form and asterisk-form unchanged.
    status, headers, payload = raw('OPTIONS', '*')
    assert status == 200 and payload == '', (status, payload)
    assert headers.get('allow') == \
        ['GET, HEAD, POST, OPTIONS'], headers
    status, _, payload = raw('GET', '/api/rooms')
    assert status == 200 and 'agi-lab' in payload, \
        (status, payload)

    print('api17-absolute-form-ok')
finally:
    srv.send_signal(signal.SIGTERM)
