#!/usr/bin/env python3
"""security-51 guard: X-Auth-Request-Id-Token claim judged.

X-Auth-Request-Id-Token is the OIDC
ID token oauth2-proxy stamps beside
X-Auth-Request-User (security-46),
X-Auth-Request-Email (security-47),
X-Auth-Request-Groups (security-48),
X-Auth-Request-Preferred-Username
(security-49) and
X-Auth-Request-Access-Token
(security-50); this origin has no front
auth layer, yet a readable ID token
was silently served. Now, after every
earlier guard:

- absent, empty, invalid-shaped and
  lookalike fields, and the ngrok-stamped
  forwarded-for/proto/host, answer 200;
- a valid X-Auth-Request-Id-Token
  value (JWT shape) is
  400 on page and /api routes, HEAD
  included, and a POST carrying one lands
  nothing;
- unknown routes keep their 404, and an
  X-Auth-Request-Id-Token line in a posted body
  is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/security51-x-auth-request-id-token.db'
PORT = 18254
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
    body = (f'room=agi-lab&agent=security51'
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
            ('/api/rooms', b'X-Auth-Request-Id-Token:\r\n'),
            ('/', b'X-Auth-Request-Id-Token: Bearer ' + JWT + b'\r\n'),
            ('/api/rooms',
             b'X-Auth-Request-Id-Token: abcdefghij0123456789\r\n'),
            ('/api/rooms',
             b'X-Auth-Request-Id-Tokens: ' + JWT + b'\r\n'),
            ('/api/rooms',
             b'X-X-Auth-Request-Id-Token: ' + JWT + b'\r\n'),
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
             b'X-Auth-Request-Id-Token: ' + JWT + b'\r\n',
             400),
            ('GET', '/',
             b'x-auth-request-id-token: ' + JWT + b'\r\n',
             400),
            ('HEAD', '/api/rooms',
             b'X-Auth-Request-Id-Token: ' + JWT + b'\r\n',
             400),
            ('GET', '/nope',
             b'X-Auth-Request-Id-Token: ' + JWT + b'\r\n',
             404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'x-auth-request-id-token refused\n', \
                (path, extra, payload)

    # A POST carrying a valid ID token is refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'x-auth-request-id-token-refused-seed',
        b'X-Auth-Request-Id-Token: ' + JWT + b'\r\n')
    assert status == 400, status
    assert payload == \
        'x-auth-request-id-token refused\n', payload
    status, _ = post('x-auth-request-id-token-seed')
    assert status == 200, status
    status, _ = post(
        'x-auth-request-id-token-body-line-seed%0A'
        'X-Auth-Request-Id-Token%3A+'
        'eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'x-auth-request-id-token-refused-seed' \
        not in payload, payload
    assert 'x-auth-request-id-token-seed' in payload, payload
    assert 'x-auth-request-id-token-body-line-seed' \
        in payload, payload

    print('security51-x-auth-request-id-token-ok')
finally:
    srv.send_signal(signal.SIGTERM)
