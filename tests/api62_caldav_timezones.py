#!/usr/bin/env python3
"""api-62 guard: declared
CalDAV-Timezones judged.

This origin is not CalDAV: it
returns no iCalendar data and
no VTIMEZONE components, yet a
client declaring CalDAV-
Timezones (RFC 7809 sec 7.1,
exactly T or F) was silently
served as if it meant
something here. Now, after
every earlier guard:

- absent, empty, invalid and
  lookalike fields answer 200
  as before;
- a valid CalDAV-Timezones
  (T or F, either case) is
  400 on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their
  404, and a CalDAV-Timezones
  line in a posted body is
  inert here.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api62-caldav-timezones.db'
PORT = 18264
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
    body = (f'room=agi-lab&agent=api62'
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
             b'CalDAV-Timezones:\r\n'),
            ('/api/rooms',
             b'CalDAV-Timezones: true\r\n'),
            ('/', b'CalDAV-Timezones: "T"\r\n'),
            ('/api/rooms',
             b'CalDAV-Timezone: T\r\n'),
            ('/api/rooms',
             b'X-CalDAV-Timezones: F\r\n'),
            ('/api/rooms',
             b'CalDAV-Timezoness: T\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid choice is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'CalDAV-Timezones: T\r\n',
             400),
            ('GET', '/',
             b'caldav-timezones: f\r\n', 400),
            ('HEAD', '/api/rooms',
             b'CalDAV-Timezones: F\r\n', 400),
            ('GET', '/nope',
             b'CalDAV-Timezones: T\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported caldav-timezones\n', \
                (path, extra, payload)

    # A POST carrying a choice refused, lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'caldav-timezones-refused-seed',
        b'CalDAV-Timezones: T\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported caldav-timezones\n', payload
    status, _ = post('caldav-timezones-seed')
    assert status == 200, status
    status, _ = post(
        'caldav-timezones-body-line-seed%0A'
        'CalDAV-Timezones%3A+T')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'caldav-timezones-refused-seed' \
        not in payload, payload
    assert 'caldav-timezones-seed' in payload, payload
    assert 'caldav-timezones-body-line-seed' \
        in payload, payload

    print('api62-caldav-timezones-ok')
finally:
    srv.send_signal(signal.SIGTERM)
