#!/usr/bin/env python3
"""api-39 guard: declared Early-Data judged.

This origin terminates no TLS, accepts no
0-RTT early data and has no replay defence,
yet a client declaring Early-Data: 1
(RFC 8470, possibly a replayed request) was
silently served, so a replayed POST could
land twice. Now, after every earlier guard
has run unchanged:

- absent and empty fields, a value that is
  not exactly "1" and a lookalike name
  answer 200 as before;
- Early-Data: 1 is 400 on page and /api
  routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and an
  Early-Data line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api39-early-data.db'
PORT = 18239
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
    body = (f'room=agi-lab&agent=api39'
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
    # empty, not exactly "1", lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Early-Data:\r\n'),
            ('/', b'Early-Data: 0\r\n'),
            ('/api/rooms', b'Early-Data: 01\r\n'),
            ('/api/rooms', b'Early-Data2: 1\r\n'),
            ('/api/rooms', b'X-Early-Data: 1\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # Early-Data: 1 is a truthful 400; HEAD
    # included; unknown route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Early-Data: 1\r\n', 400),
            ('GET', '/',
             b'early-data: 1\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Early-Data: 1\r\n', 400),
            ('GET', '/nope',
             b'Early-Data: 1\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported early-data\n', \
                (path, extra, payload)

    # A POST carrying Early-Data: 1 is refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'early-data-refused-seed',
        b'Early-Data: 1\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported early-data\n', payload
    status, _ = post('early-data-seed')
    assert status == 200, status
    status, _ = post(
        'early-data-body-line-seed%0A'
        'Early-Data%3A+1')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'early-data-refused-seed' not in payload, \
        payload
    assert 'early-data-seed' in payload, payload
    assert 'early-data-body-line-seed' in payload, \
        payload

    print('api39-early-data-ok')
finally:
    srv.send_signal(signal.SIGTERM)
