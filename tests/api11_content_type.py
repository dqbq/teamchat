#!/usr/bin/env python3
"""api-11 guard: exactly one strict Content-Type per response.

The response formatter used to interpolate the caller's
media type into the header block unchecked; it now goes
through src/api/content_type, which validates the grammar
and fails closed to text/plain. This guard pins the wire
contract at the HTTP boundary: the page, an API route, a
404 and a 405 each carry exactly one Content-Type, with
the exact values the server has always sent, so wiring the
module in changed no observable type.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api11-content-type.db'; PORT = 18211
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)

def raw(method, path, body=b''):
    req = (f'{method} {path} HTTP/1.1\r\nHost: x\r\n'
           f'Content-Length: {len(body)}\r\n'
           f'Connection: close\r\n\r\n').encode() + body
    s = socket.create_connection(('127.0.0.1', PORT),
                                 timeout=5)
    s.sendall(req)
    out = b''
    while True:
        chunk = s.recv(65536)
        if not chunk:
            break
        out += chunk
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

def expect_type(method, path, want_status, want_type):
    status, headers, payload = raw(method, path)
    assert status == want_status, (method, path, status,
                                   payload)
    types = headers.get('content-type')
    assert types == [want_type], (method, path, headers)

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

    expect_type('GET', '/', 200, 'text/html')
    expect_type('GET', '/api/rooms', 200,
                'text/plain; charset=utf-8')
    expect_type('GET', '/nope', 404, 'text/plain')
    expect_type('POST', '/api/messages?room=agi-lab', 405,
                'text/plain')
    expect_type('GET', '/api/post', 405, 'text/plain')

    print('api11-content-type-ok')
finally:
    srv.send_signal(signal.SIGTERM)
