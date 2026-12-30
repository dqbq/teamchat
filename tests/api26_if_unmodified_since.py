#!/usr/bin/env python3
"""api-26 guard: declared If-Unmodified-Since
judged.

No Last-Modified validator is issued and every
known route is dynamic, yet a client declaring
If-Unmodified-Since with a valid HTTP-date
(RFC 9110 13.1.4: proceed only if unmodified
since that date) was silently served and a POST
even landed. Now, after every earlier guard has
run unchanged:

- absent and empty fields, a garbage date
  (ignored per 13.1.4), an If-Match-shadowed
  field (13.2.2 precedence) and a lookalike
  name answer 200 as before, and such a POST
  lands;
- one valid HTTP-date in any of the three
  recipient formats is 412 on page and /api
  routes and lands nothing on POST;
- unknown routes keep their 404, and an
  If-Unmodified-Since line inside a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api26-if-unmodified-since.db'
PORT = 18226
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
    body = (f'room=agi-lab&agent=api26'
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
    # empty, garbage date, If-Match-shadowed,
    # lookalike name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms',
             b'If-Unmodified-Since:\r\n'),
            ('/', b'If-Unmodified-Since: '
                  b'yesterday\r\n'),
            ('/api/rooms',
             b'If-Match: *\r\n'
             b'If-Unmodified-Since: ' + DATE + b'\r\n'),
            ('/api/rooms',
             b'If-Unmodified-Since-X: ' + DATE
             + b'\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # One valid HTTP-date is a truthful 412 in
    # all three formats; unknown route keeps 404.
    for path, extra, want in (
            ('/api/rooms',
             b'If-Unmodified-Since: ' + DATE + b'\r\n',
             412),
            ('/',
             b'If-Unmodified-Since: Sunday, '
             b'06-Nov-94 08:49:37 GMT\r\n', 412),
            ('/api/rooms',
             b'If-Unmodified-Since: Sun Nov  6 '
             b'08:49:37 1994\r\n', 412),
            ('/nope',
             b'If-Unmodified-Since: ' + DATE + b'\r\n',
             404)):
        status, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 412:
            assert payload == 'precondition failed\n', \
                (path, extra, payload)

    # POST: a valid date is refused, lands
    # nothing; garbage-date and body-line shapes
    # land as before.
    status, payload = post(
        'if-unmodified-since-nope',
        b'If-Unmodified-Since: ' + DATE + b'\r\n')
    assert status == 412, (status, payload)
    assert payload == 'precondition failed\n', payload
    status, _ = post('if-unmodified-since-seed',
                     b'If-Unmodified-Since: '
                     b'yesterday\r\n')
    assert status == 200, status
    status, _ = post(
        'if-unmodified-since-body-line-seed%0A'
        'If-Unmodified-Since%3A+Sun%2C+06+Nov+1994')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'if-unmodified-since-seed' in payload, \
        payload
    assert 'if-unmodified-since-body-line-seed' \
        in payload, payload
    assert 'if-unmodified-since-nope' not in payload, \
        payload

    print('api26-if-unmodified-since-ok')
finally:
    srv.send_signal(signal.SIGTERM)
