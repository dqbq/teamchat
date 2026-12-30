#!/usr/bin/env python3
"""api-16 guard: asterisk-form OPTIONS answers server-wide.

RFC 9110 9.3.7: "OPTIONS *" asks what communication
options the server as a whole supports. The final arm
only knew routes, so it answered 404 even though
OPTIONS on a known route (api-14) and the full Allow
lists (api-15) already worked. Now, after every
security guard has run unchanged:

- OPTIONS * answers 200, Content-Length 0, empty
  body, exactly one
  "Allow: GET, HEAD, POST, OPTIONS" -- every method
  served on any route;
- an OPTIONS * carrying a form body creates no
  message, and the guards still bite first (a
  duplicate Host on OPTIONS * is still 400);
- near misses keep today's answers: GET/POST/
  lowercase options on "*", and OPTIONS on "**",
  "*?x" or "/*", stay 404 with no Allow; HEAD *
  stays a bodyless 404;
- known-route OPTIONS and 405 Allow lists are
  byte-unchanged, and GET/POST still work after.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api16-options-asterisk.db'; PORT = 18216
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

    # Server-wide OPTIONS: 200, empty, one full Allow.
    status, headers, payload = raw('OPTIONS', '*')
    assert status == 200, (status, payload)
    assert payload == '', repr(payload)
    assert headers.get('content-length') == ['0'], headers
    assert headers.get('allow') == \
        ['GET, HEAD, POST, OPTIONS'], headers

    # A form body on OPTIONS * posts nothing.
    status, headers, payload = raw(
        'OPTIONS', '*',
        b'room=agi-lab&agent=api16'
        b'&body=asterisk-must-not-post')
    assert status == 200 and payload == '', (status, payload)
    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, (status, payload)
    assert 'asterisk-must-not-post' not in payload, payload

    # Guards run before the final arm, unchanged: a
    # duplicate Host on OPTIONS * is still refused.
    status, headers, _ = raw('OPTIONS', '*',
                             extra=b'Host: y\r\n')
    assert status == 400, status
    assert 'allow' not in headers, headers

    # Near misses keep today's 404, no Allow.
    for method, path in (('GET', '*'), ('POST', '*'),
                         ('options', '*'),
                         ('OPTIONSX', '*'),
                         ('OPTIONS', '**'),
                         ('OPTIONS', '*?x'),
                         ('OPTIONS', '/*')):
        status, headers, payload = raw(method, path)
        assert status == 404, (method, path, status, payload)
        assert payload == 'not found', (method, path, payload)
        assert 'allow' not in headers, (method, path, headers)

    # HEAD * is still a 404 with the body suppressed.
    status, headers, payload = raw('HEAD', '*')
    assert status == 404 and payload == '', (status, payload)
    assert headers.get('content-length') == \
        [str(len('not found'))], headers
    assert 'allow' not in headers, headers

    # Known-route OPTIONS / 405 lists byte-unchanged.
    status, headers, payload = raw('OPTIONS', '/api/rooms')
    assert status == 200 and payload == '', (status, payload)
    assert headers.get('allow') == \
        ['GET, HEAD, OPTIONS'], headers
    status, headers, _ = raw('DELETE', '/api/post')
    assert status == 405, status
    assert headers.get('allow') == ['POST, OPTIONS'], headers

    # A real POST still lands after all of it.
    status, _, payload = raw(
        'POST', '/api/post',
        b'room=agi-lab&agent=api16&body=asterisk-seed')
    assert status == 200, (status, payload)
    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200 and 'asterisk-seed' in payload, \
        (status, payload)

    print('api16-options-asterisk-ok')
finally:
    srv.send_signal(signal.SIGTERM)
