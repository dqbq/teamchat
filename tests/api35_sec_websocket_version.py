#!/usr/bin/env python3
"""api-35 guard: declared Sec-WebSocket-Version judged.

This origin speaks HTTP/1.x only and never
answers a WebSocket handshake with 101, yet
a client declaring a Sec-WebSocket-Version
(RFC 6455 4.1, e.g. 13) was silently served
plain HTTP. Now, after every earlier guard
has run unchanged:

- absent and empty fields, a value that is
  not exactly one decimal version and a
  lookalike name answer 200 as before;
- one decimal version is 400 on page and
  /api routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Sec-WebSocket-Version line inside a
  posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api35-sec-websocket-version.db'
PORT = 18235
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
    body = (f'room=agi-lab&agent=api35'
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
    # empty, not one decimal version, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms',
             b'Sec-WebSocket-Version:\r\n'),
            ('/', b'Sec-WebSocket-Version: abc\r\n'),
            ('/api/rooms',
             b'Sec-WebSocket-Version: 13, 8\r\n'),
            ('/api/rooms',
             b'Sec-WebSocket-Version2: 13\r\n'),
            ('/api/rooms',
             b'X-Sec-WebSocket-Version: 13\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One decimal version is a truthful 400; HEAD
    # included; unknown route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Sec-WebSocket-Version: 13\r\n',
             400),
            ('GET', '/',
             b'sec-websocket-version: 8\r\n',
             400),
            ('HEAD', '/api/rooms',
             b'Sec-WebSocket-Version: 13\r\n',
             400),
            ('GET', '/nope',
             b'Sec-WebSocket-Version: 13\r\n',
             404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported sec-websocket-version\n', \
                (path, extra, payload)

    # A POST carrying a version is refused and
    # lands nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'ws-version-refused-seed',
        b'Sec-WebSocket-Version: 13\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported sec-websocket-version\n', payload
    status, _ = post('ws-version-seed')
    assert status == 200, status
    status, _ = post(
        'ws-version-body-line-seed%0A'
        'Sec-WebSocket-Version%3A+13')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'ws-version-refused-seed' not in payload, \
        payload
    assert 'ws-version-seed' in payload, payload
    assert 'ws-version-body-line-seed' in payload, \
        payload

    print('api35-sec-websocket-version-ok')
finally:
    srv.send_signal(signal.SIGTERM)
