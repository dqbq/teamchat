#!/usr/bin/env python3
"""api-50 guard: declared Lock-Token judged.

This origin is not WebDAV: it takes
no locks, holds no lock tokens and
offers no LOCK or UNLOCK, yet a
client declaring Lock-Token
(RFC 4918) was silently served as
if its lock had been considered.
Now, after every earlier guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid Lock-Token Coded-URL is
  400 on page and /api routes, HEAD
  included, and a POST carrying one
  lands nothing;
- unknown routes keep their 404, and a
  Lock-Token line in a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api50-lock-token.db'
PORT = 18252
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop('TEAMCHAT_OWNER_TOKEN', None)
srv = subprocess.Popen(['./teamserver', str(PORT)],
                       env=env,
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
    return status, payload.decode()

def post(marker, extra=b''):
    body = (f'room=agi-lab&agent=api50'
            f'&body={marker}').encode()
    return raw('POST', '/api/post', body, extra)

try:
    for _ in range(50):
        try:
            status, payload = raw('GET', '/api/rooms')
            if status == 200 and 'agi-lab' in payload:
                break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    # Proceeding shapes answer as before: absent,
    # empty, invalid, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Lock-Token:\r\n'),
            ('/api/rooms',
             b'Lock-Token: abc\r\n'),
            ('/', b'Lock-Token: <a b>\r\n'),
            ('/api/rooms',
             b'Lock-Token2: <http:abc>\r\n'),
            ('/api/rooms',
             b'X-Lock-Token: <http:abc>\r\n'),
            ('/api/rooms',
             b'Delta-Base: abc\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Lock-Token Coded-URL is a
    # truthful 400; HEAD included; unknown 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Lock-Token: <opaquelocktoken:abc>\r\n', 400),
            ('GET', '/',
             b'lock-token: '
             b'<http://example.com/l/1>\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Lock-Token: <http:abc>\r\n', 400),
            ('GET', '/nope',
             b'Lock-Token: <http:abc>\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported lock-token\n', \
                (path, extra, payload)

    # A POST carrying Lock-Token refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'lock-token-refused-seed',
        b'Lock-Token: <http:abc>\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported lock-token\n', payload
    status, _ = post('lock-token-seed')
    assert status == 200, status
    status, _ = post(
        'lock-token-body-line-seed%0A'
        'Lock-Token%3A+%3Chttp%3Aabc%3E')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'lock-token-refused-seed' \
        not in payload, payload
    assert 'lock-token-seed' in payload, payload
    assert 'lock-token-body-line-seed' \
        in payload, payload

    print('api50-lock-token-ok')
finally:
    srv.send_signal(signal.SIGTERM)
