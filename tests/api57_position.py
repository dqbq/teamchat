#!/usr/bin/env python3
"""api-57 guard: declared Position judged.

This origin is not WebDAV: it
has no ordered collections and
no member ordering to set, yet
a client declaring Position
(RFC 3648) was silently served
as if its ordering choice had
been honoured.
Now, after every earlier
guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid Position (first,
  last, or before/after plus
  one segment) is 400 on page
  and /api routes, HEAD
  included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Position line in a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api57-position.db'
PORT = 18259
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
    body = (f'room=agi-lab&agent=api57'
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
            ('/api/rooms', b'Position:\r\n'),
            ('/api/rooms', b'Position: middle\r\n'),
            ('/', b'Position: before a/b\r\n'),
            ('/api/rooms', b'Position2: first\r\n'),
            ('/api/rooms', b'X-Position: first\r\n'),
            ('/api/rooms',
             b'Ordering-Types: DAV:custom\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Position is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Position: first\r\n', 400),
            ('GET', '/',
             b'position: after x.html\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Position: last\r\n', 400),
            ('GET', '/nope',
             b'Position: first\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported position\n', \
                (path, extra, payload)

    # A POST carrying Position refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'position-refused-seed',
        b'Position: first\r\n')
    assert status == 400, status
    assert payload == 'unsupported position\n', payload
    status, _ = post('position-seed')
    assert status == 200, status
    status, _ = post(
        'position-body-line-seed%0A'
        'Position%3A+first')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'position-refused-seed' not in payload, payload
    assert 'position-seed' in payload, payload
    assert 'position-body-line-seed' in payload, payload

    print('api57-position-ok')
finally:
    srv.send_signal(signal.SIGTERM)
