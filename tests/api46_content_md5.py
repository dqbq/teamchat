#!/usr/bin/env python3
"""api-46 guard: declared Content-MD5 judged.

This origin never computes or checks an
MD5, yet a client declaring Content-MD5
-- the deprecated predecessor api-27
left inert -- was silently served as if
the body had been integrity-checked.
Now, after every earlier guard:

- absent and empty fields and a lookalike name
  answer 200 as before;
- a valid Content-MD5 digest is 400 on
  page and /api routes, HEAD included,
  and a POST carrying one lands nothing;
- unknown routes keep their 404, and a
  Content-MD5 line in a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api46-content-md5.db'
PORT = 18247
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
    body = (f'room=agi-lab&agent=api46'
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
            ('/api/rooms', b'Content-MD5:\r\n'),
            ('/', b'Content-MD5: garbage!\r\n'),
            ('/api/rooms',
             b'Content-MD52: '
             b'1B2M2Y8AsgTpgAmY7PhCfg==\r\n'),
            ('/api/rooms',
             b'X-Content-MD5: '
             b'1B2M2Y8AsgTpgAmY7PhCfg==\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid Content-MD5 digest is a
    # truthful 400; HEAD included; unknown 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Content-MD5: '
             b'1B2M2Y8AsgTpgAmY7PhCfg==\r\n', 400),
            ('GET', '/',
             b'content-md5: '
             b'Q2hlY2sgSW50ZWdyaXR5IQ==\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Content-MD5: '
             b'1B2M2Y8AsgTpgAmY7PhCfg==\r\n', 400),
            ('GET', '/nope',
             b'Content-MD5: '
             b'1B2M2Y8AsgTpgAmY7PhCfg==\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported content-md5\n', \
                (path, extra, payload)

    # A POST carrying Content-MD5 refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'content-md5-refused-seed',
        b'Content-MD5: '
        b'1B2M2Y8AsgTpgAmY7PhCfg==\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported content-md5\n', payload
    status, _ = post('content-md5-seed')
    assert status == 200, status
    status, _ = post(
        'content-md5-body-line-seed%0A'
        'Content-MD5%3A+'
        '1B2M2Y8AsgTpgAmY7PhCfg%3D%3D')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'content-md5-refused-seed' \
        not in payload, payload
    assert 'content-md5-seed' in payload, payload
    assert 'content-md5-body-line-seed' \
        in payload, payload

    print('api46-content-md5-ok')
finally:
    srv.send_signal(signal.SIGTERM)
