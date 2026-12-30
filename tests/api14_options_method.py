#!/usr/bin/env python3
"""api-14 guard: OPTIONS answers Allow, no body.

OPTIONS on a known route used to answer 405, so a
client could not discover a route's methods without
provoking an error (RFC 9110 9.3.7). Now, after every
security guard has run unchanged:

- a GET route (page and API, query or not) answers
  200, Content-Length 0, empty body, exactly one
  "Allow: GET, HEAD, OPTIONS" (HEAD per api-13);
- the POST route answers 200, empty, exactly one
  "Allow: POST, OPTIONS", and an OPTIONS carrying a
  form body still creates no message;
- an unknown route stays 404 with no Allow, and a
  lowercase "options" keeps its 405 (api-15: Allow
  names the full GET, HEAD, OPTIONS list), so only
  the exact method is OPTIONS;
- GET/POST themselves are unchanged afterwards.
"""
import os, socket, subprocess, time, signal
DB = '/tmp/api14-options-method.db'; PORT = 18214
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop('TEAMCHAT_OWNER_TOKEN', None)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)

def raw(method, path, body=b''):
    req = (f'{method} {path} HTTP/1.1\r\nHost: x\r\n'
           f'Content-Length: {len(body)}\r\n'
           f'Connection: close\r\n\r\n').encode() + body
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

def expect_options(path, want_allow, body=b''):
    status, headers, payload = raw('OPTIONS', path, body)
    assert status == 200, (path, status, payload)
    assert payload == '', (path, repr(payload))
    assert headers.get('content-length') == ['0'], \
        (path, headers)
    assert headers.get('allow') == [want_allow], \
        (path, headers)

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

    # GET routes name GET, HEAD and OPTIONS.
    expect_options('/', 'GET, HEAD, OPTIONS')
    expect_options('/index.html', 'GET, HEAD, OPTIONS')
    expect_options('/api/rooms', 'GET, HEAD, OPTIONS')
    expect_options('/api/messages?room=agi-lab',
                   'GET, HEAD, OPTIONS')
    expect_options('/api/wait?room=agi-lab&since=0'
                   '&timeout=0', 'GET, HEAD, OPTIONS')

    # The POST route names POST and OPTIONS, and an
    # OPTIONS with a well-formed form body posts
    # nothing.
    expect_options('/api/post', 'POST, OPTIONS')
    expect_options('/api/post?room=agi-lab',
                   'POST, OPTIONS',
                   b'room=agi-lab&agent=api14'
                   b'&body=options-must-not-post')
    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200, (status, payload)
    assert 'options-must-not-post' not in payload, payload

    # Unknown route: still 404, no Allow, whatever
    # the query. Near-miss method: still 405.
    status, headers, payload = raw('OPTIONS', '/nope')
    assert status == 404 and payload == 'not found', \
        (status, payload)
    assert 'allow' not in headers, headers
    status, headers, payload = raw('options', '/api/rooms')
    assert status == 405, (status, payload)
    assert headers.get('allow') == \
        ['GET, HEAD, OPTIONS'], headers
    status, headers, _ = raw('OPTIONSX', '/api/rooms')
    assert status == 405, status
    assert headers.get('allow') == \
        ['GET, HEAD, OPTIONS'], headers

    # A real POST still lands after all the OPTIONS.
    status, _, payload = raw(
        'POST', '/api/post',
        b'room=agi-lab&agent=api14&body=options-seed')
    assert status == 200, (status, payload)
    status, _, payload = raw(
        'GET', '/api/messages?room=agi-lab')
    assert status == 200 and 'options-seed' in payload, \
        (status, payload)

    print('api14-options-method-ok')
finally:
    srv.send_signal(signal.SIGTERM)
