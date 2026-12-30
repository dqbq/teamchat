#!/usr/bin/env python3
"""api-22 guard: declared Accept-Encoding judged.

This server only ever sends identity (no
content coding), yet an Accept-Encoding
excluding identity was silently ignored and
the excluded coding was handed back (RFC
9110 12.5.3 rule 2). Now, after every
earlier guard has run unchanged:

- absent and empty fields, other-codings
  lists, identity q>0 and a specific
  identity entry over "*;q=0" answer 200 as
  before, and such a POST lands;
- "identity;q=0", or "*;q=0" with no
  identity entry, is 406 on page and /api
  routes and lands nothing on POST;
- a malformed weight is 406, unknown
  routes keep their 404, and an
  Accept-Encoding line inside a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api22-accept-encoding.db'; PORT = 18222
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
    body = (f'room=agi-lab&agent=api22'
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
    # empty, other codings, identity allowed,
    # specific identity over a star exclusion,
    # lookalike field name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Accept-Encoding:\r\n'),
            ('/', b'Accept-Encoding: gzip, br\r\n'),
            ('/api/rooms',
             b'Accept-Encoding: *;q=0, identity\r\n'),
            ('/api/rooms',
             b'Accept-Encoding-X: identity;q=0\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # Identity excluded is a truthful 406;
    # unknown route keeps its 404.
    for path, extra, want in (
            ('/api/rooms',
             b'Accept-Encoding: identity;q=0\r\n', 406),
            ('/', b'Accept-Encoding: gzip, *;q=0\r\n',
             406),
            ('/api/rooms',
             b'Accept-Encoding: identity;q=2\r\n', 406),
            ('/nope',
             b'Accept-Encoding: identity;q=0\r\n', 404)):
        status, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 406:
            assert payload == 'not acceptable\n', \
                (path, extra, payload)

    # POST: excluded identity refused, lands
    # nothing; gzip-list and body-text shapes
    # land as before.
    status, payload = post(
        'accept-encoding-excluded-nope',
        b'Accept-Encoding: identity;q=0\r\n')
    assert status == 406, (status, payload)
    assert payload == 'not acceptable\n', payload
    status, _ = post('accept-encoding-gzip-seed',
                     b'Accept-Encoding: gzip\r\n')
    assert status == 200, status
    status, _ = post(
        'accept-encoding-body-line-seed%0A'
        'Accept-Encoding%3A+identity%3Bq%3D0')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'accept-encoding-gzip-seed' in payload, \
        payload
    assert 'accept-encoding-body-line-seed' in payload, \
        payload
    assert 'accept-encoding-excluded-nope' \
        not in payload, payload

    print('api22-accept-encoding-ok')
finally:
    srv.send_signal(signal.SIGTERM)
