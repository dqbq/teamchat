#!/usr/bin/env python3
"""api-55 guard: declared Destination judged.

This origin is not WebDAV: it
has no collections and no
COPY/MOVE relocation, yet a
client declaring Destination
(RFC 4918) was silently served
as if its relocation had
happened.
Now, after every earlier
guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid Destination (exactly
  one absolute-URI) is 400
  on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Destination line in a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api55-destination.db'
PORT = 18257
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
    body = (f'room=agi-lab&agent=api55'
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
            ('/api/rooms', b'Destination:\r\n'),
            ('/api/rooms', b'Destination: /relative\r\n'),
            ('/', b'Destination: junk\r\n'),
            ('/api/rooms', b'Destination2: http://x/y\r\n'),
            ('/api/rooms',
             b'X-Destination: http://x/y\r\n'),
            ('/api/rooms', b'If: junk\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Destination is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Destination: http://x/y\r\n', 400),
            ('GET', '/', b'destination: https://x/y\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Destination: http://x/z\r\n', 400),
            ('GET', '/nope',
             b'Destination: http://x/y\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported destination\n', \
                (path, extra, payload)

    # A POST carrying Destination refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'destination-refused-seed',
        b'Destination: http://x/y\r\n')
    assert status == 400, status
    assert payload == 'unsupported destination\n', payload
    status, _ = post('destination-seed')
    assert status == 200, status
    status, _ = post(
        'destination-body-line-seed%0A'
        'Destination%3A+http%3A%2F%2Fx%2Fy')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'destination-refused-seed' not in payload, payload
    assert 'destination-seed' in payload, payload
    assert 'destination-body-line-seed' in payload, payload

    print('api55-destination-ok')
finally:
    srv.send_signal(signal.SIGTERM)
