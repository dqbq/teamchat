#!/usr/bin/env python3
"""api-20 guard: declared If-Match is judged.

If-Match was never judged: a client declaring a
specific entity-tag precondition was silently
served, and a POST landed, though this server
issues no ETag so the tag can never match under
strong comparison (RFC 9110 13.1.1). Now, after
every earlier guard has run unchanged:

- absent If-Match and a single star answer 200
  as before, star POST lands;
- a specific strong or weak tag answers 412 on
  page and /api routes; a tagged POST is 412
  and lands nothing;
- an empty, star-mixed or unquoted field is
  400;
- unknown routes keep their 404, and an
  If-Match line inside a posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api20-if-match.db'; PORT = 18220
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
    body = (f'room=agi-lab&agent=api20'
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

    # Proceeding shapes answer as before.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'If-Match: *\r\n'),
            ('/', b'If-Match: *\r\n'),
            ('/api/rooms', b'If-Match-X: "a"\r\n')):
        status, _, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # Specific tags are a truthful 412.
    for path, extra in (
            ('/api/rooms', b'If-Match: "abc"\r\n'),
            ('/api/messages?room=agi-lab',
             b'If-Match: W/"abc"\r\n'),
            ('/', b'If-Match: "a", "b"\r\n')):
        status, headers, payload = raw(
            'GET', path, extra=extra)
        assert status == 412, (path, extra, status)
        assert payload == 'precondition failed\n', \
            (path, extra, payload)
        assert headers.get('content-length') == \
            [str(len(payload))], (path, headers)

    # Malformed fields are 400; unknown route
    # keeps its 404 even with a tag declared.
    for path, extra, want in (
            ('/api/rooms', b'If-Match:\r\n', 400),
            ('/api/rooms', b'If-Match: *, "a"\r\n', 400),
            ('/api/rooms', b'If-Match: abc\r\n', 400),
            ('/nope', b'If-Match: "a"\r\n', 404)):
        status, _, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 400:
            assert payload == 'invalid if-match\n', \
                (path, extra, payload)

    # POST: tagged refused, lands nothing; star
    # and body-text If-Match land as before.
    status, _, payload = post(
        'if-match-tag-nope', b'If-Match: "abc"\r\n')
    assert status == 412, (status, payload)
    status, _, _ = post('if-match-star-seed',
                        b'If-Match: *\r\n')
    assert status == 200, status
    status, _, _ = post(
        'if-match-body-line-seed%0A'
        'If-Match%3A+%22a%22')
    assert status == 200, status

    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'if-match-star-seed' in payload, payload
    assert 'if-match-body-line-seed' in payload, payload
    assert 'if-match-tag-nope' not in payload, payload

    print('api20-if-match-ok')
finally:
    srv.send_signal(signal.SIGTERM)
