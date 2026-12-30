#!/usr/bin/env python3
"""api-60 guard: declared
If-Schedule-Tag-Match judged.

This origin is not CalDAV: it
has no scheduling object
resources and no schedule-tag
to match, yet a client
declaring If-Schedule-Tag-Match
(RFC 6638 sec 8.3, one quoted
opaque-tag) was silently served
as if its precondition had been
checked. Now, after every
earlier guard:

- absent, empty, invalid and
  lookalike fields answer 200
  as before;
- a valid If-Schedule-Tag-Match
  (one non-empty quoted tag) is
  400 on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their
  404, and an If-Schedule-Tag-
  Match line in a posted body
  is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api60-if-schedule-tag-match.db'
PORT = 18262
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
    body = (f'room=agi-lab&agent=api60'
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
            ('/api/rooms',
             b'If-Schedule-Tag-Match:\r\n'),
            ('/api/rooms',
             b'If-Schedule-Tag-Match: 12ab34\r\n'),
            ('/', b'If-Schedule-Tag-Match: ""\r\n'),
            ('/api/rooms',
             b'If-Schedule-Tag-Matchs: "12ab34"\r\n'),
            ('/api/rooms',
             b'X-If-Schedule-Tag-Match: "12ab34"\r\n'),
            ('/api/rooms',
             b'Schedule-Tags: "12ab34"\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid tag is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'If-Schedule-Tag-Match: "12ab34-cd56ef"\r\n',
             400),
            ('GET', '/',
             b'if-schedule-tag-match: "12ab34"\r\n', 400),
            ('HEAD', '/api/rooms',
             b'If-Schedule-Tag-Match: "12ab34"\r\n', 400),
            ('GET', '/nope',
             b'If-Schedule-Tag-Match: "12ab34"\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported if-schedule-tag-match\n', \
                (path, extra, payload)

    # A POST carrying a tag refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'if-schedule-tag-match-refused-seed',
        b'If-Schedule-Tag-Match: "12ab34"\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported if-schedule-tag-match\n', payload
    status, _ = post('if-schedule-tag-match-seed')
    assert status == 200, status
    status, _ = post(
        'if-schedule-tag-match-body-line-seed%0A'
        'If-Schedule-Tag-Match%3A+%2212ab34%22')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'if-schedule-tag-match-refused-seed' \
        not in payload, payload
    assert 'if-schedule-tag-match-seed' in payload, payload
    assert 'if-schedule-tag-match-body-line-seed' \
        in payload, payload

    print('api60-if-schedule-tag-match-ok')
finally:
    srv.send_signal(signal.SIGTERM)
