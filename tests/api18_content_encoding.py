#!/usr/bin/env python3
"""api-18 guard: declared Content-Encoding on the
form POST is judged before the handler.

The handler parses body bytes as urlencoded form
fields exactly as received, so a body declared
"Content-Encoding: gzip" was silently misread as
form fields -- a client that believed it sent a
compressed shape had another shape stored. RFC
9110 8.4.1 gives that refusal 415. Now, after
every earlier guard has run unchanged:

- absent Content-Encoding and a single "identity"
  (any case, OWS tolerated) post exactly as
  before and land;
- gzip/deflate/br/unknown codings, a list, an
  empty value and a duplicate field (even
  identical identity) answer 415 and land
  nothing;
- the declaration is judged only on POST
  /api/post: a read carrying the field is
  untouched, and a Content-Encoding line inside
  the posted body is inert text that lands.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api18-content-encoding.db'; PORT = 18218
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
    body = (f'room=agi-lab&agent=api18'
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

    # Absent and single identity land as before.
    status, _, _ = post('ce-absent-seed')
    assert status == 200, status
    status, _, _ = post(
        'ce-identity-seed',
        b'Content-Encoding: identity\r\n')
    assert status == 200, status
    status, _, _ = post(
        'ce-identity-case-seed',
        b'content-encoding:  IDENTITY\t\r\n')
    assert status == 200, status

    # Every other declaration is 415, lands nothing.
    for marker, extra in (
            ('ce-gzip-nope',
             b'Content-Encoding: gzip\r\n'),
            ('ce-deflate-nope',
             b'Content-Encoding: deflate\r\n'),
            ('ce-br-nope',
             b'Content-Encoding: br\r\n'),
            ('ce-list-nope',
             b'Content-Encoding: gzip, identity\r\n'),
            ('ce-empty-nope',
             b'Content-Encoding:\r\n'),
            ('ce-dup-nope',
             b'Content-Encoding: identity\r\n'
             b'Content-Encoding: identity\r\n')):
        status, headers, payload = post(marker, extra)
        assert status == 415, (marker, status, payload)
        assert payload == \
            'unsupported content-encoding\n', \
            (marker, payload)
        assert headers.get('content-length') == \
            [str(len(payload))], (marker, headers)

    # A read carrying the field is untouched, and
    # the line inside a body is inert text.
    status, _, payload = raw(
        'GET', '/api/rooms',
        extra=b'Content-Encoding: gzip\r\n')
    assert status == 200 and 'agi-lab' in payload, \
        (status, payload)
    status, _, _ = post(
        'ce-body-line-seed%0A'
        'Content-Encoding%3A+gzip')
    assert status == 200, status

    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    for marker in ('ce-absent-seed',
                   'ce-identity-seed',
                   'ce-identity-case-seed',
                   'ce-body-line-seed'):
        assert marker in payload, (marker, payload)
    for marker in ('ce-gzip-nope', 'ce-deflate-nope',
                   'ce-br-nope', 'ce-list-nope',
                   'ce-empty-nope', 'ce-dup-nope'):
        assert marker not in payload, (marker, payload)

    print('api18-content-encoding-ok')
finally:
    srv.send_signal(signal.SIGTERM)
