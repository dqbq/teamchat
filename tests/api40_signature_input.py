#!/usr/bin/env python3
"""api-40 guard: declared Signature-Input judged.

This origin holds no signing keys and verifies
no HTTP Message Signature (RFC 9421), yet a
client declaring Signature-Input parameters was
silently served, as if its signature had been
checked. Now, after every earlier guard has run
unchanged:

- absent and empty fields and a lookalike name
  answer 200 as before;
- a non-empty Signature-Input is 400 on page
  and /api routes, HEAD included, and a POST
  carrying one lands nothing;
- unknown routes keep their 404, and a
  Signature-Input line inside a posted body is
  inert.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api40-signature-input.db'
PORT = 18241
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
    body = (f'room=agi-lab&agent=api40'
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
    # empty, OWS-only, lookalike, bare Signature.
    for path, extra in (
            ('/api/rooms', b''),
            ('/api/rooms', b'Signature-Input:\r\n'),
            ('/', b'Signature-Input:  \t\r\n'),
            ('/api/rooms',
             b'Signature-Input2: sig1=()\r\n'),
            ('/api/rooms',
             b'X-Signature-Input: sig1=()\r\n'),
            ('/api/rooms', b'Signature: sig1=:abc:\r\n')):
        status, _ = raw('GET', path, extra=extra)
        assert status == 200, (path, extra, status)

    # A declared Signature-Input is a truthful
    # 400; HEAD included; unknown route 404.
    for method, path, extra, want in (
            ('GET', '/api/rooms',
             b'Signature-Input: sig1=("@method")'
             b';keyid="k"\r\n', 400),
            ('GET', '/',
             b'signature-input: sig1=()\r\n', 400),
            ('HEAD', '/api/rooms',
             b'Signature-Input: sig1=()\r\n', 400),
            ('GET', '/nope',
             b'Signature-Input: sig1=()\r\n', 404)):
        status, payload = raw(method, path,
                              extra=extra)
        assert status == want, (method, path,
                                extra, status)
        if want == 400 and method == 'GET':
            assert payload == \
                'unsupported signature-input\n', \
                (path, extra, payload)

    # A POST carrying Signature-Input is refused
    # and lands nothing; a body line is inert
    # and a plain POST lands as before.
    status, payload = post(
        'signature-input-refused-seed',
        b'Signature-Input: sig1=()\r\n')
    assert status == 400, status
    assert payload == \
        'unsupported signature-input\n', payload
    status, _ = post('signature-input-seed')
    assert status == 200, status
    status, _ = post(
        'signature-input-body-line-seed%0A'
        'Signature-Input%3A+sig1%3D()')
    assert status == 200, status

    status, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, status
    assert 'signature-input-refused-seed' \
        not in payload, payload
    assert 'signature-input-seed' in payload, payload
    assert 'signature-input-body-line-seed' \
        in payload, payload

    print('api40-signature-input-ok')
finally:
    srv.send_signal(signal.SIGTERM)
