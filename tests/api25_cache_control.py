#!/usr/bin/env python3
"""api-25 guard: declared Cache-Control judged.

Every response carries no-store, so no stored
response exists, yet an only-if-cached request
(RFC 9111 5.2.1.7: only a stored response, else
504) was silently handed a fresh origin
response and a POST even landed. Now, after
every earlier guard has run unchanged:

- absent and empty fields, no-cache/no-store/
  max-age lists, a quoted extension value
  carrying the directive name as text, and
  lookalike names answer 200 as before, and
  such a POST lands;
- only-if-cached, alone or among others, is
  504 on page and /api routes and lands
  nothing on POST;
- unknown routes keep their 404, and a
  Cache-Control line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api25-cache-control.db'; PORT = 18225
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
    body = (f'room=agi-lab&agent=api25'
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
    # empty, honoured directives, quoted text,
    # lookalike names.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Cache-Control:\r\n'),
            ('/', b'Cache-Control: no-cache\r\n'),
            ('/api/rooms',
             b'Cache-Control: max-age=0, no-store\r\n'),
            ('/api/rooms',
             b'Cache-Control: x-ext="a, '
             b'only-if-cached"\r\n'),
            ('/api/rooms',
             b'Cache-Control-X: only-if-cached\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # only-if-cached is a truthful 504 with its
    # reason phrase; unknown route keeps 404.
    for path, extra, want in (
            ('/api/rooms',
             b'Cache-Control: only-if-cached\r\n', 504),
            ('/',
             b'Cache-Control: no-cache, '
             b'ONLY-IF-CACHED\r\n', 504),
            ('/nope',
             b'Cache-Control: only-if-cached\r\n', 404)):
        status, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 504:
            assert payload == 'no stored response\n', \
                (path, extra, payload)

    # POST: only-if-cached refused, lands
    # nothing; no-cache and body-text shapes
    # land as before.
    status, payload = post(
        'only-if-cached-nope',
        b'Cache-Control: only-if-cached\r\n')
    assert status == 504, (status, payload)
    assert payload == 'no stored response\n', payload
    status, _ = post('cache-control-seed',
                     b'Cache-Control: no-cache\r\n')
    assert status == 200, status
    status, _ = post(
        'cache-control-body-line-seed%0A'
        'Cache-Control%3A+only-if-cached')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'cache-control-seed' in payload, payload
    assert 'cache-control-body-line-seed' in payload, \
        payload
    assert 'only-if-cached-nope' not in payload, payload

    print('api25-cache-control-ok')
finally:
    srv.send_signal(signal.SIGTERM)
