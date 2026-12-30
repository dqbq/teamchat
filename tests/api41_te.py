#!/usr/bin/env python3
"""api-41 guard: declared TE judged.

This origin applies no transfer coding and
sends no trailer section, yet a client
declaring a TE coding (RFC 9110 10.1.4) was
silently served as if that response framing
negotiation had been honoured. Now, after
every earlier guard has run unchanged:

- absent, empty, trailers-only and lookalike
  fields answer 200 as before;
- a TE naming any other coding is 400 on
  page and /api routes, HEAD included, and
  a POST carrying one lands nothing;
- unknown routes keep their 404, and a TE
  line inside a posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api41-te.db'
PORT = 18242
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
    body = (f'room=agi-lab&agent=api41'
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
    # empty, OWS-only, trailers-only, lookalike.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'TE:\r\n'),
            ('/', b'TE:  \t\r\n'),
            ('/api/rooms', b'TE: trailers\r\n'),
            ('/api/rooms', b'TE2: gzip\r\n'),
            ('/api/rooms', b'X-TE: gzip\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A declared coding is a truthful 400; HEAD
    # included; unknown route 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'TE: gzip\r\n', 400),
            ('GET', '/',
             b'te: trailers, deflate;q=0.5\r\n', 400),
            ('HEAD', '/api/rooms',
             b'TE: compress\r\n', 400),
            ('GET', '/nope',
             b'TE: gzip\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported te\n', \
                (path, extra, payload)

    # A POST carrying a TE coding is refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'te-refused-seed', b'TE: gzip\r\n')
    assert status == 400, status
    assert payload == 'unsupported te\n', payload
    status, _ = post('te-seed')
    assert status == 200, status
    status, _ = post(
        'te-body-line-seed%0ATE%3A+gzip')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'te-refused-seed' not in payload, payload
    assert 'te-seed' in payload, payload
    assert 'te-body-line-seed' in payload, payload

    print('api41-te-ok')
finally:
    srv.send_signal(signal.SIGTERM)
