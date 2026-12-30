#!/usr/bin/env python3
"""api-44 guard: declared Want-Repr-Digest judged.

This origin computes and verifies no
representation digest (RFC 9530), yet a
client declaring Want-Repr-Digest -- left
inert by api-33/api-43 -- was silently served.
Now, after every earlier guard:

- absent and empty fields and a lookalike name
  answer 200 as before;
- a positive Want-Repr-Digest is 400 on page
  and /api routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Want-Repr-Digest line in a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api44-want-repr-digest.db'
PORT = 18245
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
    body = (f'room=agi-lab&agent=api44'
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
    # empty, all-zero, invalid, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Want-Repr-Digest:\r\n'),
            ('/', b'Want-Repr-Digest: sha-256=0\r\n'),
            ('/api/rooms',
             b'Want-Repr-Digest2: sha-256=10\r\n'),
            ('/api/rooms',
             b'X-Want-Repr-Digest: sha-256=10\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A positive Want-Repr-Digest is a truthful
    # 400; HEAD included; unknown route 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Want-Repr-Digest: sha-256=10\r\n', 400),
            ('GET', '/',
             b'want-repr-digest: sha-256=1\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Want-Repr-Digest: sha-256=10\r\n', 400),
            ('GET', '/nope',
             b'Want-Repr-Digest: sha-256=10\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported want-repr-digest\n', \
                (path, extra, payload)

    # A POST carrying Want-Repr-Digest refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'want-repr-digest-refused-seed',
        b'Want-Repr-Digest: sha-256=10\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported want-repr-digest\n', payload
    status, _ = post('want-repr-digest-seed')
    assert status == 200, status
    status, _ = post(
        'want-repr-digest-body-line-seed%0A'
        'Want-Repr-Digest%3A+sha-256%3D10')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'want-repr-digest-refused-seed' \
        not in payload, payload
    assert 'want-repr-digest-seed' in payload, payload
    assert 'want-repr-digest-body-line-seed' \
        in payload, payload

    print('api44-want-repr-digest-ok')
finally:
    srv.send_signal(signal.SIGTERM)
