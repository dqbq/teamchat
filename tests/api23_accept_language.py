#!/usr/bin/env python3
"""api-23 guard: declared Accept-Language judged.

The server-authored representation is
English, yet an Accept-Language explicitly
excluding English was silently ignored and
the excluded language was handed back.
Now, after every earlier guard has run
unchanged:

- absent and empty fields, other-languages
  lists (a Bangla-only browser), a dialect
  exclusion, English q>0 and a specific en
  entry over "*;q=0" answer 200 as before,
  and such a POST lands;
- "en;q=0", or "*;q=0" with no en entry,
  is 406 on page and /api routes and lands
  nothing on POST;
- a malformed range is 406, unknown
  routes keep their 404, and an
  Accept-Language line inside a posted
  body is inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api23-accept-language.db'; PORT = 18223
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
    body = (f'room=agi-lab&agent=api23'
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
    # empty, other languages only, dialect
    # exclusion, English allowed, specific en
    # over a star exclusion, lookalike name.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Accept-Language:\r\n'),
            ('/', b'Accept-Language: bn-BD, bn;q=0.9\r\n'),
            ('/api/rooms',
             b'Accept-Language: en-GB;q=0\r\n'),
            ('/api/rooms',
             b'Accept-Language: *;q=0, en\r\n'),
            ('/api/rooms',
             b'Accept-Language-X: en;q=0\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # English explicitly excluded is a truthful
    # 406; unknown route keeps its 404.
    for path, extra, want in (
            ('/api/rooms',
             b'Accept-Language: en;q=0\r\n', 406),
            ('/', b'Accept-Language: bn, *;q=0\r\n',
             406),
            ('/api/rooms',
             b'Accept-Language: en_GB\r\n', 406),
            ('/nope',
             b'Accept-Language: en;q=0\r\n', 404)):
        status, payload = raw('GET', path, extra=extra)
        assert status == want, (path, extra, status)
        if want == 406:
            assert payload == 'not acceptable\n', \
                (path, extra, payload)

    # POST: excluded English refused, lands
    # nothing; Bangla-list and body-text shapes
    # land as before.
    status, payload = post(
        'accept-language-excluded-nope',
        b'Accept-Language: en;q=0\r\n')
    assert status == 406, (status, payload)
    assert payload == 'not acceptable\n', payload
    status, _ = post('accept-language-bn-seed',
                     b'Accept-Language: bn\r\n')
    assert status == 200, status
    status, _ = post(
        'accept-language-body-line-seed%0A'
        'Accept-Language%3A+en%3Bq%3D0')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'accept-language-bn-seed' in payload, \
        payload
    assert 'accept-language-body-line-seed' in payload, \
        payload
    assert 'accept-language-excluded-nope' \
        not in payload, payload

    print('api23-accept-language-ok')
finally:
    srv.send_signal(signal.SIGTERM)
