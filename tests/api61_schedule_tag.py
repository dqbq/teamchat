#!/usr/bin/env python3
"""api-61 guard: declared
Schedule-Tag judged.

This origin is not CalDAV: it
has no scheduling object
resources and issues no
schedule-tag, yet a client
declaring Schedule-Tag
(RFC 6638 sec 8.2, one quoted
opaque-tag) was silently served
as if it meant something
here. Now, after every
earlier guard:

- absent, empty, invalid and
  lookalike fields answer 200
  as before;
- a valid Schedule-Tag
  (one non-empty quoted tag) is
  400 on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their
  404, and a Schedule-Tag line
  in a posted body is inert
  here.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api61-schedule-tag.db'
PORT = 18263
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
    body = (f'room=agi-lab&agent=api61'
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
             b'Schedule-Tag:\r\n'),
            ('/api/rooms',
             b'Schedule-Tag: 12ab34\r\n'),
            ('/', b'Schedule-Tag: ""\r\n'),
            ('/api/rooms',
             b'Schedule-Tags: "12ab34"\r\n'),
            ('/api/rooms',
             b'X-Schedule-Tag: "12ab34"\r\n'),
            ('/api/rooms',
             b'If-Schedule-Tag-Match: "12ab34"\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid tag is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Schedule-Tag: "12ab34-cd56ef"\r\n',
             400),
            ('GET', '/',
             b'schedule-tag: "12ab34"\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Schedule-Tag: "12ab34"\r\n', 400),
            ('GET', '/nope',
             b'Schedule-Tag: "12ab34"\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported schedule-tag\n', \
                (path, extra, payload)

    # A POST carrying a tag refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'schedule-tag-refused-seed',
        b'Schedule-Tag: "12ab34"\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported schedule-tag\n', payload
    status, _ = post('schedule-tag-seed')
    assert status == 200, status
    status, _ = post(
        'schedule-tag-body-line-seed%0A'
        'Schedule-Tag%3A+%2212ab34%22')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'schedule-tag-refused-seed' \
        not in payload, payload
    assert 'schedule-tag-seed' in payload, payload
    assert 'schedule-tag-body-line-seed' \
        in payload, payload

    print('api61-schedule-tag-ok')
finally:
    srv.send_signal(signal.SIGTERM)
