#!/usr/bin/env python3
"""api-54 guard: declared Overwrite judged.

This origin is not WebDAV: it
has no collections and no
COPY/MOVE destination, yet a
client declaring Overwrite
(RFC 4918) was silently served
as if its replace-or-refuse
instruction had been honoured.
Now, after every earlier
guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid Overwrite (exactly
  T or F, either case) is 400
  on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and an
  Overwrite line in a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api54-overwrite.db'
PORT = 18256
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
    body = (f'room=agi-lab&agent=api54'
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
            ('/api/rooms', b'Overwrite:\r\n'),
            ('/api/rooms', b'Overwrite: true\r\n'),
            ('/', b'Overwrite: 1\r\n'),
            ('/api/rooms', b'Overwrite2: T\r\n'),
            ('/api/rooms',
             b'X-Overwrite: F\r\n'),
            ('/api/rooms', b'If: junk\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Overwrite is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Overwrite: T\r\n', 400),
            ('GET', '/', b'overwrite: f\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Overwrite: F\r\n', 400),
            ('GET', '/nope',
             b'Overwrite: T\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported overwrite\n', \
                (path, extra, payload)

    # A POST carrying Overwrite refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'overwrite-refused-seed',
        b'Overwrite: T\r\n')
    assert status == 400, status
    assert payload == 'unsupported overwrite\n', payload
    status, _ = post('overwrite-seed')
    assert status == 200, status
    status, _ = post(
        'overwrite-body-line-seed%0A'
        'Overwrite%3A+T')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'overwrite-refused-seed' not in payload, payload
    assert 'overwrite-seed' in payload, payload
    assert 'overwrite-body-line-seed' in payload, payload

    print('api54-overwrite-ok')
finally:
    srv.send_signal(signal.SIGTERM)
