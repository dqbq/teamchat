#!/usr/bin/env python3
"""api-21 guard: declared If-None-Match judged.

If-None-Match was never judged: a star
precondition was silently ignored, a POST
landed and a GET re-sent the whole body,
though every known route has a current
representation (RFC 9110 13.1.2). Now, after
every earlier guard has run unchanged:

- absent field and specific tags (strong,
  weak, list -- never matching, no ETag
  issued) answer 200 as before, tagged POST
  lands;
- a single star answers 304 with an empty
  body on page and /api GET routes, and 412
  on POST, landing nothing;
- an empty, star-mixed or unquoted field is
  400;
- unknown routes keep their 404, and an
  If-None-Match line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api21-if-none-match.db'; PORT = 18221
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
    headers = {}
    for line in lines[1:]:
        if ': ' in line:
            k, v = line.split(': ', 1)
            headers.setdefault(k.lower(), []).append(v)
    return status, headers, payload.decode()

def post(marker, extra=b''):
    body = (f'room=agi-lab&agent=api21'
            f'&body={marker}').encode()
    return raw('POST', '/api/post', body, extra)

try:
    for _ in range(50):
        try:
            status, _, payload = raw('GET', '/api/rooms')
            if status == 200 and 'agi-lab' in payload:
                break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    # Proceeding shapes answer as before: absent,
    # specific tags, lookalike field name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'If-None-Match: "abc"\r\n'),
            ('/', b'If-None-Match: W/"a", "b"\r\n'),
            ('/api/rooms', b'If-None-Match-X: *\r\n')):
        status, _, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # Star on GET is a truthful 304, empty body.
    for path in ('/api/rooms', '/',
                 '/api/messages?room=agi-lab'):
        status, headers, payload = raw(
            'GET', path, extra=b'If-None-Match: *\r\n')
        assert status == 304, (path, status)
        assert payload == '', (path, payload)
        assert headers.get('content-length') == ['0'], \
            (path, headers)

    # Malformed fields are 400; unknown route
    # keeps its 404 even with a star declared.
    for path, extra, want in (
            ('/api/rooms', b'If-None-Match:\r\n', 400),
            ('/api/rooms',
             b'If-None-Match: *, "a"\r\n', 400),
            ('/api/rooms', b'If-None-Match: abc\r\n', 400),
            ('/nope', b'If-None-Match: *\r\n', 404)):
        status, _, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 400:
            assert payload == 'invalid if-none-match\n', \
                (path, extra, payload)

    # POST: star refused 412, lands nothing;
    # tagged and body-text shapes land as before.
    status, _, payload = post(
        'if-none-match-star-nope',
        b'If-None-Match: *\r\n')
    assert status == 412, (status, payload)
    assert payload == 'precondition failed\n', payload
    status, _, _ = post('if-none-match-tag-seed',
                        b'If-None-Match: "abc"\r\n')
    assert status == 200, status
    status, _, _ = post(
        'if-none-match-body-line-seed%0A'
        'If-None-Match%3A+*')
    assert status == 200, status

    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'if-none-match-tag-seed' in payload, payload
    assert 'if-none-match-body-line-seed' in payload, \
        payload
    assert 'if-none-match-star-nope' not in payload, \
        payload

    print('api21-if-none-match-ok')
finally:
    srv.send_signal(signal.SIGTERM)
