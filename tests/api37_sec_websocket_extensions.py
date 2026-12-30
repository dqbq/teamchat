#!/usr/bin/env python3
"""api-37 guard: declared Sec-WebSocket-Extensions judged.

This origin speaks HTTP/1.x only and never
answers a WebSocket handshake with 101 or
confirms an extension, yet a client
declaring Sec-WebSocket-Extensions (RFC 6455
4.1) was silently served plain HTTP. Now,
after every earlier guard has run unchanged:

- absent and empty fields, a value that is
  not one valid extension list and a
  lookalike name answer 200 as before;
- one valid extension list is 400 on page
  and /api routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Sec-WebSocket-Extensions line inside a
  posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api37-sec-websocket-extensions.db'
PORT = 18237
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
    body = (f'room=agi-lab&agent=api37'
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
    # empty, not a valid list, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms',
             b'Sec-WebSocket-Extensions:\r\n'),
            ('/', b'Sec-WebSocket-Extensions: "deflate"\r\n'),
            ('/api/rooms',
             b'Sec-WebSocket-Extensions: my ext\r\n'),
            ('/api/rooms',
             b'Sec-WebSocket-Extensions2: permessage-deflate\r\n'),
            ('/api/rooms',
             b'X-Sec-WebSocket-Extensions: permessage-deflate\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One valid list is a truthful 400; HEAD
    # included; unknown route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Sec-WebSocket-Extensions: permessage-deflate\r\n',
             400),
            ('GET', '/',
             b'sec-websocket-extensions: permessage-deflate; client_max_window_bits\r\n',
             400),
            ('HEAD', '/api/rooms',
             b'Sec-WebSocket-Extensions: permessage-deflate\r\n',
             400),
            ('GET', '/nope',
             b'Sec-WebSocket-Extensions: permessage-deflate\r\n',
             404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported sec-websocket-extensions\n', \
                (path, extra, payload)

    # A POST carrying a list is refused and
    # lands nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'ws-extensions-refused-seed',
        b'Sec-WebSocket-Extensions: permessage-deflate\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported sec-websocket-extensions\n', payload
    status, _ = post('ws-extensions-seed')
    assert status == 200, status
    status, _ = post(
        'ws-extensions-body-line-seed%0A'
        'Sec-WebSocket-Extensions%3A+permessage-deflate')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'ws-extensions-refused-seed' not in payload, \
        payload
    assert 'ws-extensions-seed' in payload, payload
    assert 'ws-extensions-body-line-seed' in payload, \
        payload

    print('api37-sec-websocket-extensions-ok')
finally:
    srv.send_signal(signal.SIGTERM)
