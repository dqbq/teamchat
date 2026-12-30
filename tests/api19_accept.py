#!/usr/bin/env python3
"""api-19 guard: declared Accept is judged
against the media type each route offers.

Page routes offer text/html, /api routes offer
text/plain, but Accept was never judged: a
json-only client was silently handed text/plain
and a q=0 exclusion was ignored. RFC 9110
12.5.1 gives that refusal 406. Now, after every
earlier guard has run unchanged:

- absent Accept, */*, text/* and the exact
  offered type answer 200 as before;
- application/json-only on an /api route, and
  text/plain-only on the page, answer 406;
- a specific q=0 exclusion beats a wildcard
  allow, an exact allow beats text/* q=0;
- a POST declaring json-only is 406 and lands
  nothing; the same POST with */* lands;
- an Accept line inside a posted body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api19-accept.db'; PORT = 18219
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
    body = (f'room=agi-lab&agent=api19'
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

    # Allowing shapes answer as before.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Accept: */*\r\n'),
            ('/api/rooms', b'Accept: text/*\r\n'),
            ('/api/rooms',
             b'Accept: application/json, '
             b'text/plain;q=0.5\r\n'),
            ('/api/rooms',
             b'Accept: text/*;q=0, '
             b'text/plain;q=0.001\r\n'),
            ('/', b'Accept: text/html,'
             b'application/xhtml+xml,*/*;q=0.8\r\n')):
        status, _, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # Non-allowing shapes are a truthful 406.
    for path, extra in (
            ('/api/rooms',
             b'Accept: application/json\r\n'),
            ('/api/messages?room=agi-lab',
             b'Accept: application/json\r\n'),
            ('/api/rooms',
             b'Accept: text/plain;q=0, */*\r\n'),
            ('/api/rooms', b'Accept:\r\n'),
            ('/api/rooms',
             b'Accept: text/plain;q=2\r\n'),
            ('/', b'Accept: text/plain\r\n'),
            ('/', b'Accept: application/json\r\n')):
        status, headers, payload = raw(
            'GET', path, extra=extra)
        assert status == 406, (path, extra, status)
        assert payload == 'not acceptable\n', \
            (path, extra, payload)
        assert headers.get('content-length') == \
            [str(len(payload))], (path, headers)

    # POST: json-only refused, lands nothing;
    # */* and body-text Accept land as before.
    status, _, payload = post(
        'accept-json-nope',
        b'Accept: application/json\r\n')
    assert status == 406, (status, payload)
    status, _, _ = post('accept-star-seed',
                        b'Accept: */*\r\n')
    assert status == 200, status
    status, _, _ = post(
        'accept-body-line-seed%0A'
        'Accept%3A+application%2Fjson')
    assert status == 200, status

    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'accept-star-seed' in payload, payload
    assert 'accept-body-line-seed' in payload, payload
    assert 'accept-json-nope' not in payload, payload

    print('api19-accept-ok')
finally:
    srv.send_signal(signal.SIGTERM)
