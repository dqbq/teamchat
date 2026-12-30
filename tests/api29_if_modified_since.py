#!/usr/bin/env python3
"""api-29 guard: declared If-Modified-Since
judged.

No Last-Modified validator is issued and every
known route is dynamic, yet a client declaring
If-Modified-Since with a valid HTTP-date on
GET/HEAD (RFC 9110 13.1.3: 304 if unmodified
since that date) was silently served 200 as if
no precondition had been declared. Now, after
every earlier guard has run unchanged:

- absent and empty fields, a garbage date
  (ignored per 13.1.3), an If-None-Match-
  shadowed field (13.2.2 precedence) and a
  lookalike name answer 200 as before;
- one valid HTTP-date in any of the three
  recipient formats is 400 on page and /api
  routes, HEAD included;
- unknown routes keep their 404, a POST
  carrying a valid date lands as before
  (13.1.3: other methods MUST ignore it),
  and an If-Modified-Since line inside a
  posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api29-if-modified-since.db'
PORT = 18229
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
    body = (f'room=agi-lab&agent=api29'
            f'&body={marker}').encode()
    return raw('POST', '/api/post', body, extra)

DATE = b'Sun, 06 Nov 1994 08:49:37 GMT'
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
    # empty, garbage date, If-None-Match-shadowed
    # (a specific tag never matches, api-21),
    # lookalike name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms',
             b'If-Modified-Since:\r\n'),
            ('/', b'If-Modified-Since: '
                  b'yesterday\r\n'),
            ('/api/rooms',
             b'If-None-Match: "x"\r\n'
             b'If-Modified-Since: ' + DATE + b'\r\n'),
            ('/api/rooms',
             b'If-Modified-Since-X: ' + DATE
             + b'\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One valid HTTP-date is a truthful 400 in
    # all three formats, HEAD included; unknown
    # route keeps 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'If-Modified-Since: ' + DATE + b'\r\n',
             400),
            ('GET', '/',
             b'If-Modified-Since: Sunday, '
             b'06-Nov-94 08:49:37 GMT\r\n', 400),
            ('GET', '/api/rooms',
             b'If-Modified-Since: Sun Nov  6 '
             b'08:49:37 1994\r\n', 400),
            ('HEAD', '/api/rooms',
             b'If-Modified-Since: ' + DATE + b'\r\n',
             400),
            ('GET', '/nope',
             b'If-Modified-Since: ' + DATE + b'\r\n',
             404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported if-modified-since\n', \
                (path, extra, payload)

    # POST: other methods MUST ignore the
    # precondition, so a valid date lands as
    # before; a body line is inert too.
    status, _ = post(
        'if-modified-since-seed',
        b'If-Modified-Since: ' + DATE + b'\r\n')
    assert status == 200, status
    status, _ = post(
        'if-modified-since-body-line-seed%0A'
        'If-Modified-Since%3A+Sun%2C+06+Nov+1994')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'if-modified-since-seed' in payload, \
        payload
    assert 'if-modified-since-body-line-seed' \
        in payload, payload

    print('api29-if-modified-since-ok')
finally:
    srv.send_signal(signal.SIGTERM)
