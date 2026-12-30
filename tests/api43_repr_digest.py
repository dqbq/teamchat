#!/usr/bin/env python3
"""api-43 guard: declared Repr-Digest judged.

This origin computes and verifies no
representation digest (RFC 9530), yet a
client declaring Repr-Digest -- left inert
by api-27/api-33 -- was silently served.
Now, after every earlier guard:

- absent and empty fields and a lookalike name
  answer 200 as before;
- a non-empty Repr-Digest is 400 on page
  and /api routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Repr-Digest line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api43-repr-digest.db'
PORT = 18244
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
    body = (f'room=agi-lab&agent=api43'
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
    # empty, OWS-only, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Repr-Digest:\r\n'),
            ('/', b'Repr-Digest:  \t\r\n'),
            ('/api/rooms',
             b'Repr-Digest2: sha-256=:abc:\r\n'),
            ('/api/rooms',
             b'X-Repr-Digest: sha-256=:abc:\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A declared Repr-Digest is a truthful
    # 400; HEAD included; unknown route 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Repr-Digest: sha-256=:aGVsbG8=:\r\n', 400),
            ('GET', '/',
             b'repr-digest: sha-256=:abc:\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Repr-Digest: sha-256=:abc:\r\n', 400),
            ('GET', '/nope',
             b'Repr-Digest: sha-256=:abc:\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported repr-digest\n', \
                (path, extra, payload)

    # A POST carrying Repr-Digest is refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'repr-digest-refused-seed',
        b'Repr-Digest: sha-256=:abc:\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported repr-digest\n', payload
    status, _ = post('repr-digest-seed')
    assert status == 200, status
    status, _ = post(
        'repr-digest-body-line-seed%0A'
        'Repr-Digest%3A+sig1%3D%3Aabc%3A')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'repr-digest-refused-seed' \
        not in payload, payload
    assert 'repr-digest-seed' in payload, payload
    assert 'repr-digest-body-line-seed' \
        in payload, payload

    print('api43-repr-digest-ok')
finally:
    srv.send_signal(signal.SIGTERM)
