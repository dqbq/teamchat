#!/usr/bin/env python3
"""api-56 guard: declared Apply-To-Redirect-Ref judged.

This origin is not WebDAV: it
has no redirect references and
no target resource, yet a
client declaring Apply-To-
Redirect-Ref (RFC 4437) was
silently served as if its
apply-to choice had been
honoured.
Now, after every earlier
guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid Apply-To-Redirect-Ref
  (exactly T or F) is 400
  on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and an
  Apply-To-Redirect-Ref line in a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api56-apply-to-redirect-ref.db'
PORT = 18258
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
    body = (f'room=agi-lab&agent=api56'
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
            ('/api/rooms',
             b'Apply-To-Redirect-Ref:\r\n'),
            ('/api/rooms',
             b'Apply-To-Redirect-Ref: true\r\n'),
            ('/', b'Apply-To-Redirect-Ref: junk\r\n'),
            ('/api/rooms',
             b'Apply-To-Redirect-Ref2: T\r\n'),
            ('/api/rooms',
             b'X-Apply-To-Redirect-Ref: T\r\n'),
            ('/api/rooms', b'Destination: junk\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Apply-To-Redirect-Ref is a
    # truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Apply-To-Redirect-Ref: T\r\n', 400),
            ('GET', '/',
             b'apply-to-redirect-ref: F\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Apply-To-Redirect-Ref: t\r\n', 400),
            ('GET', '/nope',
             b'Apply-To-Redirect-Ref: T\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported apply-to-redirect-ref\n', \
                (path, extra, payload)

    # A POST carrying Apply-To-Redirect-Ref
    # refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'apply-ref-refused-seed',
        b'Apply-To-Redirect-Ref: T\r\n')
    assert status == 400, status
    assert payload == 'unsupported apply-to-redirect-ref\n', payload
    status, _ = post('apply-ref-seed')
    assert status == 200, status
    status, _ = post(
        'apply-ref-body-line-seed%0A'
        'Apply-To-Redirect-Ref%3A+T')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'apply-ref-refused-seed' not in payload, payload
    assert 'apply-ref-seed' in payload, payload
    assert 'apply-ref-body-line-seed' in payload, payload

    print('api56-apply-to-redirect-ref-ok')
finally:
    srv.send_signal(signal.SIGTERM)
