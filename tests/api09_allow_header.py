#!/usr/bin/env python3
"""api-09 guard: 405 responses carry Allow (RFC 9110 15.5.6).

The server answered wrong-method requests with 405 but no Allow
header, discarding the allowed method its route table had matched.
This guard pins the repaired contract at the HTTP boundary:

- wrong method on a GET route (API and page alias alike) is 405
  with exactly one "Allow: GET, HEAD, OPTIONS", query or not;
- wrong method on the POST route is 405 with
  "Allow: POST, OPTIONS" and still creates no message;
- 404 (unknown route, any method) and a served 200 carry no
  Allow at all. api-14: exact OPTIONS on a known route is the
  one 200 that does carry Allow (pinned in
  tests/api14_options_method.py). api-15: the 405 names the
  same full method list as OPTIONS, not just the primary.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api09-allow-header.db'; PORT = 18209
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

def raw(method, path, body=b''):
    req = (f'{method} {path} HTTP/1.1\r\nHost: x\r\n'
           f'Content-Length: {len(body)}\r\nConnection: close\r\n\r\n'
           ).encode() + body
    s = socket.create_connection(('127.0.0.1', PORT), timeout=5)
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

def expect_405(method, path, want_allow, body=b''):
    status, headers, payload = raw(method, path, body)
    assert status == 405, (method, path, status, payload)
    assert payload == 'method not allowed', (method, path, payload)
    assert headers.get('allow') == [want_allow], (method, path, headers)

def expect_no_allow(method, path, want_status, body=b''):
    status, headers, payload = raw(method, path, body)
    assert status == want_status, (method, path, status, payload)
    assert 'allow' not in headers, (method, path, headers)
    return payload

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

    # GET routes name GET, with or without a query; page alias too.
    expect_405('POST', '/api/messages?room=agi-lab',
               'GET, HEAD, OPTIONS')
    expect_405('DELETE', '/api/tasks?room=agi-lab',
               'GET, HEAD, OPTIONS')
    expect_405('PUT', '/api/wait?room=agi-lab&since=0&timeout=0',
               'GET, HEAD, OPTIONS')
    expect_405('POST', '/', 'GET, HEAD, OPTIONS')
    # api-13: HEAD is GET-minus-body now, not a 405;
    # DELETE keeps the page-alias Allow coverage.
    expect_405('DELETE', '/index.html', 'GET, HEAD, OPTIONS')

    # The one POST route names POST, and a wrong-method post with
    # a well-formed body still creates nothing.
    expect_405('GET', '/api/post', 'POST, OPTIONS')
    expect_405('PUT', '/api/post?room=agi-lab', 'POST, OPTIONS',
               b'room=agi-lab&agent=api09&body=allow-must-not-post')
    payload = expect_no_allow('GET', '/api/messages?room=agi-lab', 200)
    assert 'allow-must-not-post' not in payload, payload

    # Unknown routes are 404 with no Allow, whatever the method;
    # a served route is 200 with no Allow.
    expect_no_allow('GET', '/nope', 404)
    expect_no_allow('POST', '/api/postXYZ', 404,
                    b'room=agi-lab&agent=api09&body=nope')
    expect_no_allow('GET', '/api/rooms', 200)

    print('api09-allow-header-ok')
finally:
    srv.send_signal(signal.SIGTERM)
