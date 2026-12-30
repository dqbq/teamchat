#!/usr/bin/env python3
"""api-45 guard: declared HTTP2-Settings judged.

This origin speaks HTTP/1.x only and has
no h2c handler (RFC 9113 3.2), yet a
client declaring HTTP2-Settings -- the
h2c companion api-32 left inert -- was
silently served.
Now, after every earlier guard:

- absent and empty fields and a lookalike name
  answer 200 as before;
- a valid HTTP2-Settings payload is 400 on
  page and /api routes, HEAD included,
  and a POST carrying one lands nothing;
- unknown routes keep their 404, and an
  HTTP2-Settings line in a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api45-http2-settings.db'
PORT = 18246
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
    body = (f'room=agi-lab&agent=api45'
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
            ('/api/rooms', b'HTTP2-Settings:\r\n'),
            ('/', b'HTTP2-Settings: AAMA\r\n'),
            ('/api/rooms',
             b'HTTP2-Settings2: AAMAAABk\r\n'),
            ('/api/rooms',
             b'X-HTTP2-Settings: AAMAAABk\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid HTTP2-Settings payload is a
    # truthful 400; HEAD included; unknown 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'HTTP2-Settings: AAMAAABk\r\n', 400),
            ('GET', '/',
             b'http2-settings: AAMAAABkAAQAAP__\r\n', 400),
            ('HEAD', '/api/rooms',
             b'HTTP2-Settings: AAMAAABk\r\n', 400),
            ('GET', '/nope',
             b'HTTP2-Settings: AAMAAABk\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported http2-settings\n', \
                (path, extra, payload)

    # A POST carrying HTTP2-Settings refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'http2-settings-refused-seed',
        b'HTTP2-Settings: AAMAAABk\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported http2-settings\n', payload
    status, _ = post('http2-settings-seed')
    assert status == 200, status
    status, _ = post(
        'http2-settings-body-line-seed%0A'
        'HTTP2-Settings%3A+AAMAAABk')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'http2-settings-refused-seed' \
        not in payload, payload
    assert 'http2-settings-seed' in payload, payload
    assert 'http2-settings-body-line-seed' \
        in payload, payload

    print('api45-http2-settings-ok')
finally:
    srv.send_signal(signal.SIGTERM)
