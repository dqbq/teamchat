#!/usr/bin/env python3
"""api-31 guard: declared Trailer judged.

No trailer section is ever read here --
chunked transfer coding is refused and
bodies are Content-Length framed -- yet a
client declaring "Trailer: X-Checksum"
(RFC 9110 6.5.1) was silently served as if
the promised trailer fields did not matter.
Now, after every earlier guard has run
unchanged:

- absent and empty fields, a value that is
  not a valid field-name list and a
  lookalike name answer 200 as before;
- one valid field-name list is 400 on page
  and /api routes, HEAD included, and a
  POST carrying one lands nothing;
- unknown routes keep their 404, and a
  Trailer line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api31-trailer.db'
PORT = 18231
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
    body = (f'room=agi-lab&agent=api31'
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
    # empty, not a field-name list, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Trailer:\r\n'),
            ('/', b'Trailer: "X-Checksum"\r\n'),
            ('/api/rooms', b'Trailer: X Checksum\r\n'),
            ('/api/rooms',
             b'Trailer-X: X-Checksum\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One valid field-name list is a truthful 400;
    # HEAD included; unknown route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Trailer: X-Checksum\r\n', 400),
            ('GET', '/',
             b'Trailer: X-Checksum, Expires\r\n',
             400),
            ('HEAD', '/api/rooms',
             b'Trailer: X-Checksum\r\n', 400),
            ('GET', '/nope',
             b'Trailer: X-Checksum\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported trailer\n', \
                (path, extra, payload)

    # A POST carrying a valid list is refused and
    # lands nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post('trailer-refused-seed',
                           b'Trailer: X-Checksum\r\n')
    assert status == 400, status
    assert payload == 'unsupported trailer\n', payload
    status, _ = post('trailer-seed')
    assert status == 200, status
    status, _ = post(
        'trailer-body-line-seed%0A'
        'Trailer%3A+X-Checksum')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'trailer-refused-seed' not in payload, \
        payload
    assert 'trailer-seed' in payload, payload
    assert 'trailer-body-line-seed' in payload, \
        payload

    print('api31-trailer-ok')
finally:
    srv.send_signal(signal.SIGTERM)
