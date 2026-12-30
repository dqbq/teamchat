#!/usr/bin/env python3
"""api-28 guard: declared Prefer judged.

No preference is honoured or applied, yet
a client declaring Prefer (RFC 7240: e.g.
return=minimal, respond-async, wait, or
handling=strict, expecting Preference-Applied
when honoured) was silently served and
a POST even landed as if none was declared.
Now,
after every earlier guard has run unchanged:

- absent and empty fields and a lookalike
  name answer 200 as before, and such a POST
  lands;
- any non-empty Prefer is 400 on
  page and /api routes and lands nothing on
  POST;
- unknown routes keep their 404, and a
  Prefer line inside a posted body
  is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api28-prefer.db'
PORT = 18228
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
    body = (f'room=agi-lab&agent=api28'
            f'&body={marker}').encode()
    return raw('POST', '/api/post', body, extra)

PREF = b'return=minimal'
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
    # empty, lookalike name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Prefer:\r\n'),
            ('/', b'Prefer:  \t\r\n'),
            ('/api/rooms',
             b'Prefer-X: ' + PREF
             + b'\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A declared preference is a truthful 400 on
    # page and /api routes, any field case;
    # unknown route keeps 404.
    for path, extra, want in (
            ('/api/rooms',
             b'Prefer: ' + PREF + b'\r\n',
             400),
            ('/',
             b'prefer: respond-async\r\n',
             400),
            ('/nope',
             b'Prefer: ' + PREF + b'\r\n',
             404)):
        status, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 400:
            assert payload == \
                'unsupported prefer\n', \
                (path, extra, payload)

    # POST: a declared preference is refused, lands
    # nothing; empty-field and body-line shapes
    # land as before.
    status, payload = post(
        'prefer-nope',
        b'Prefer: ' + PREF + b'\r\n')
    assert status == 400, (status, payload)
    assert payload == \
        'unsupported prefer\n', payload
    status, _ = post('prefer-seed',
                     b'Prefer:\r\n')
    assert status == 200, status
    status, _ = post(
        'prefer-body-line-seed%0A'
        'Prefer%3A+return%3Dminimal')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'prefer-seed' in payload, payload
    assert 'prefer-body-line-seed' \
        in payload, payload
    assert 'prefer-nope' not in payload, \
        payload

    print('api28-prefer-ok')
finally:
    srv.send_signal(signal.SIGTERM)
