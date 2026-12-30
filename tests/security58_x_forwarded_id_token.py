#!/usr/bin/env python3
"""security-58 guard: X-Forwarded-Id-Token claim judged.

X-Forwarded-Id-Token is the OIDC
ID token a forward-auth layer stamps
beside X-Forwarded-User
(security-41), X-Forwarded-Email (44),
X-Forwarded-Groups (45),
X-Forwarded-Preferred-Username (52),
X-Forwarded-Name (55),
X-Forwarded-Roles (56) and
X-Forwarded-Access-Token (57); its
X-Auth-Request- twin fell to
security-58. This origin has no front
auth layer, yet a readable ID token
was silently served. Now, after every
earlier guard:

- absent, empty, invalid-shaped and
  lookalike fields, and the ngrok-stamped
  forwarded-for/proto/host, answer 200;
- a valid X-Forwarded-Id-Token
  value (JWT shape) is
  400 on page and /api routes, HEAD
  included, and a POST carrying one lands
  nothing;
- unknown routes keep their 404, and an
  X-Forwarded-Id-Token line in a posted body
  is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/security58-x-forwarded-id-token.db'
PORT = 18358
JWT = b'eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123'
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
    body = (f'room=agi-lab&agent=security58'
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
    # empty, invalid, lookalike, tunnel-stamped.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'X-Forwarded-Id-Token:\r\n'),
            ('/', b'X-Forwarded-Id-Token: Bearer ' + JWT + b'\r\n'),
            ('/api/rooms',
             b'X-Forwarded-Id-Token: abcdefghij0123456789\r\n'),
            ('/api/rooms',
             b'X-Forwarded-Id-Tokens: ' + JWT + b'\r\n'),
            ('/api/rooms',
             b'X-X-Forwarded-Id-Token: ' + JWT + b'\r\n'),
            ('/api/rooms',
             b'X-Forwarded-For: 1.2.3.4\r\n'
             b'X-Forwarded-Proto: https\r\n'
             b'X-Forwarded-Host: x.ngrok.app\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid ID token is a truthful 400; HEAD
    # included; unknown route keeps its 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'X-Forwarded-Id-Token: ' + JWT + b'\r\n',
             400),
            ('GET', '/',
             b'x-forwarded-id-token: ' + JWT + b'\r\n',
             400),
            ('HEAD', '/api/rooms',
             b'X-Forwarded-Id-Token: ' + JWT + b'\r\n',
             400),
            ('GET', '/nope',
             b'X-Forwarded-Id-Token: ' + JWT + b'\r\n',
             404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'x-forwarded-id-token refused\n', \
                (path, extra, payload)

    # A POST carrying a valid ID token is refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'x-forwarded-id-token-refused-seed',
        b'X-Forwarded-Id-Token: ' + JWT + b'\r\n')
    assert status == 400, status
    assert payload == \
        'x-forwarded-id-token refused\n', payload
    status, _ = post('x-forwarded-id-token-seed')
    assert status == 200, status
    status, _ = post(
        'x-forwarded-id-token-body-line-seed%0A'
        'X-Forwarded-Id-Token%3A+'
        'eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'x-forwarded-id-token-refused-seed' \
        not in payload, payload
    assert 'x-forwarded-id-token-seed' in payload, payload
    assert 'x-forwarded-id-token-body-line-seed' \
        in payload, payload

    print('security58-x-forwarded-id-token-ok')
finally:
    srv.send_signal(signal.SIGTERM)
