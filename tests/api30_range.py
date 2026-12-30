#!/usr/bin/env python3
"""api-30 guard: declared Range judged.

No partial content is implemented and every
known route is dynamic, yet a client declaring
"Range: bytes=0-99" on GET/HEAD (RFC 9110
14.2: a 206 partial response) was silently
served the full 200 representation as if no
range had been declared. Now, after every
earlier guard has run unchanged:

- absent and empty fields, garbage, an unknown
  unit (14.2: MUST ignore), a reversed spec,
  an If-Range-shadowed field and a lookalike
  name answer 200 as before;
- one valid byte range set in any spec form
  is 400 on page and /api routes, HEAD
  included;
- unknown routes keep their 404, a POST
  carrying a valid range lands as before,
  and a Range line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api30-range.db'
PORT = 18230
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
    body = (f'room=agi-lab&agent=api30'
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
    # empty, garbage, unknown unit, reversed
    # spec, If-Range-shadowed, lookalike name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Range:\r\n'),
            ('/', b'Range: banana\r\n'),
            ('/api/rooms', b'Range: items=0-9\r\n'),
            ('/api/rooms', b'Range: bytes=9-2\r\n'),
            ('/api/rooms',
             b'If-Range: "x"\r\n'
             b'Range: bytes=0-9\r\n'),
            ('/api/rooms',
             b'Range-X: bytes=0-9\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One valid byte range set is a truthful 400
    # in every spec form, HEAD included; unknown
    # route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Range: bytes=0-99\r\n', 400),
            ('GET', '/',
             b'Range: bytes=100-\r\n', 400),
            ('GET', '/api/rooms',
             b'Range: bytes=-500\r\n', 400),
            ('GET', '/api/rooms',
             b'Range: bytes=0-0, 10-19\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Range: bytes=0-99\r\n', 400),
            ('GET', '/nope',
             b'Range: bytes=0-99\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported range\n', \
                (path, extra, payload)

    # POST carrying a valid range lands as
    # before; a body line is inert too.
    status, _ = post('range-seed',
                     b'Range: bytes=0-9\r\n')
    assert status == 200, status
    status, _ = post(
        'range-body-line-seed%0A'
        'Range%3A+bytes%3D0-9')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'range-seed' in payload, payload
    assert 'range-body-line-seed' in payload, \
        payload

    print('api30-range-ok')
finally:
    srv.send_signal(signal.SIGTERM)
