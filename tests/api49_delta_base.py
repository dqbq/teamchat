#!/usr/bin/env python3
"""api-49 guard: declared Delta-Base judged.

This origin holds no base instances,
computes no delta and never sends an
IM field, yet a client declaring
Delta-Base (RFC 3229) was silently
served a full response as if its
base instance had been considered.
Now, after every earlier guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid Delta-Base entity-tag is
  400 on page and /api routes, HEAD
  included, and a POST carrying one
  lands nothing;
- unknown routes keep their 404, and a
  Delta-Base line in a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api49-delta-base.db'
PORT = 18251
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
    body = (f'room=agi-lab&agent=api49'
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
            ('/api/rooms', b'Delta-Base:\r\n'),
            ('/api/rooms',
             b'Delta-Base: abc\r\n'),
            ('/', b'Delta-Base: "a b"\r\n'),
            ('/api/rooms',
             b'Delta-Base2: "abc"\r\n'),
            ('/api/rooms',
             b'X-Delta-Base: "abc"\r\n'),
            ('/api/rooms',
             b'A-IM: vcdiff;q=0\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Delta-Base entity-tag is a
    # truthful 400; HEAD included; unknown 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Delta-Base: "abc"\r\n', 400),
            ('GET', '/',
             b'delta-base: '
             b'W/"abc123"\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Delta-Base: "abc"\r\n', 400),
            ('GET', '/nope',
             b'Delta-Base: "abc"\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported delta-base\n', \
                (path, extra, payload)

    # A POST carrying Delta-Base refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'delta-base-refused-seed',
        b'Delta-Base: "abc"\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported delta-base\n', payload
    status, _ = post('delta-base-seed')
    assert status == 200, status
    status, _ = post(
        'delta-base-body-line-seed%0A'
        'Delta-Base%3A+%22abc%22')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'delta-base-refused-seed' \
        not in payload, payload
    assert 'delta-base-seed' in payload, payload
    assert 'delta-base-body-line-seed' \
        in payload, payload

    print('api49-delta-base-ok')
finally:
    srv.send_signal(signal.SIGTERM)
