#!/usr/bin/env python3
"""api-53 guard: declared If judged.

This origin is not WebDAV: it
holds no locks and evaluates
no lock-token or etag condition,
yet a client declaring If
(RFC 4918) was silently served
as if its condition had been
met. Now, after every earlier
guard:

- absent, empty, invalid and
  lookalike fields answer 200 as before;
- a valid If (a parenthesised
  <token> or [etag] condition
  list, tagged or not) is 400
  on page and /api routes,
  HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and an
  If line in a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api53-if.db'
PORT = 18255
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
    body = (f'room=agi-lab&agent=api53'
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
            ('/api/rooms', b'If:\r\n'),
            ('/api/rooms', b'If: junk\r\n'),
            ('/', b'If: ()\r\n'),
            ('/api/rooms', b'If2: (<urn:x>)\r\n'),
            ('/api/rooms',
             b'X-If: (<urn:x>)\r\n'),
            ('/api/rooms', b'Timeout: Second-\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A valid If is a truthful 400; HEAD
    # included; unknown routes keep 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'If: (<opaquelocktoken:x>)\r\n', 400),
            ('GET', '/', b'if: (Not ["etag"])\r\n', 400),
            ('HEAD', '/api/rooms',
             b'If: <http://x/y> (<urn:x>)\r\n', 400),
            ('GET', '/nope',
             b'If: (<urn:x>)\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported if\n', \
                (path, extra, payload)

    # A POST carrying If refused and lands
    # nothing; a body line is inert and a
    # plain POST lands as before.
    status, payload = post(
        'if-refused-seed',
        b'If: (<urn:x>)\r\n')
    assert status == 400, status
    assert payload == 'unsupported if\n', payload
    status, _ = post('if-seed')
    assert status == 200, status
    status, _ = post(
        'if-body-line-seed%0A'
        'If%3A+(%3Curn%3Ax%3E)')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'if-refused-seed' not in payload, payload
    assert 'if-seed' in payload, payload
    assert 'if-body-line-seed' in payload, payload

    print('api53-if-ok')
finally:
    srv.send_signal(signal.SIGTERM)
