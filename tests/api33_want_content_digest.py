#!/usr/bin/env python3
"""api-33 guard: declared Want-Content-Digest judged.

This origin computes no digest and never
sends a Content-Digest of the response
content, yet a client declaring
"Want-Content-Digest: sha-256=10"
(RFC 9530) was silently served with no
digest to verify integrity against. Now,
after every earlier guard has run
unchanged:

- absent and empty fields, an all-zero
  preference dictionary, a value that is
  not a valid preference dictionary and
  a lookalike name answer 200 as before;
- one valid dictionary with a positive
  preference is 400 on page and /api
  routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Want-Content-Digest line inside a
  posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api33-want-content-digest.db'
PORT = 18233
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
    body = (f'room=agi-lab&agent=api33'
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
    # empty, all-zero, not a dictionary, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms',
             b'Want-Content-Digest:\r\n'),
            ('/api/rooms',
             b'Want-Content-Digest: sha-256=0\r\n'),
            ('/', b'Want-Content-Digest: sha-256\r\n'),
            ('/api/rooms',
             b'Want-Content-Digest: SHA-256=10\r\n'),
            ('/api/rooms',
             b'X-Want-Content-Digest: sha-256=10\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One valid dictionary with a positive
    # preference is a truthful 400; HEAD
    # included; unknown route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Want-Content-Digest: sha-256=10\r\n',
             400),
            ('GET', '/',
             b'Want-Content-Digest: '
             b'unixsum=0, sha-512=3\r\n',
             400),
            ('HEAD', '/api/rooms',
             b'Want-Content-Digest: sha-256=1\r\n',
             400),
            ('GET', '/nope',
             b'Want-Content-Digest: sha-256=10\r\n',
             404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported want-content-digest\n', \
                (path, extra, payload)

    # A POST carrying a positive preference is
    # refused and lands nothing; a body line is
    # inert and a plain POST lands as before.
    status, payload = post(
        'want-digest-refused-seed',
        b'Want-Content-Digest: sha-256=10\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported want-content-digest\n', payload
    status, _ = post('want-digest-seed')
    assert status == 200, status
    status, _ = post(
        'want-digest-body-line-seed%0A'
        'Want-Content-Digest%3A+sha-256%3D10')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'want-digest-refused-seed' not in payload, \
        payload
    assert 'want-digest-seed' in payload, payload
    assert 'want-digest-body-line-seed' in payload, \
        payload

    print('api33-want-content-digest-ok')
finally:
    srv.send_signal(signal.SIGTERM)
