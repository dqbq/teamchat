#!/usr/bin/env python3
"""api-12 guard: declared Content-Type on POST /api/post.

The post handler form-parses the body, but a body
declared as JSON, plain text or multipart used to be
silently misread as form fields. A declared type other
than the one form type (or empty/duplicate) is now a
truthful 415 before the handler and nothing lands;
absent (legacy curl/agent clients) and the declared
form type, bare or with a charset parameter, post as
before, and reads are untouched.
"""
import os, socket, subprocess, time, signal
import urllib.parse, urllib.request
DB = '/tmp/api12-post-content-type.db'; PORT = 18212
BASE = f'http://127.0.0.1:{PORT}'
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop('TEAMCHAT_OWNER_TOKEN', None)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)

def messages():
    return urllib.request.urlopen(
        BASE + '/api/messages?room=lab',
        timeout=5).read().decode()

def raw(request):
    s = socket.create_connection(('127.0.0.1', PORT),
                                 timeout=5)
    try:
        s.sendall(request)
        s.shutdown(socket.SHUT_WR)
        out = b''
        while True:
            part = s.recv(65536)
            if not part:
                break
            out += part
        return out.decode(errors='replace')
    finally:
        s.close()

def post(head, marker):
    payload = urllib.parse.urlencode(
        {'room': 'lab', 'agent': 'api-12',
         'body': marker}).encode()
    request = (head + b'Content-Length: '
               + str(len(payload)).encode()
               + b'\r\n\r\n' + payload)
    resp = raw(request)
    return int(resp.split(' ', 2)[1]), resp

try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + '/api/rooms',
                                   timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    # Declared non-form types: 415 each, nothing lands.
    for ctype, marker in [
            (b'application/json',
             'json-must-not-land'),
            (b'text/plain', 'plain-must-not-land'),
            (b'multipart/form-data; boundary=abc',
             'multipart-must-not-land'),
            (b'', 'empty-type-must-not-land')]:
        st, resp = post(
            b'POST /api/post HTTP/1.1\r\nHost: x\r\n'
            b'Content-Type: ' + ctype + b'\r\n', marker)
        assert st == 415, (ctype, st, resp)
        assert 'Unsupported Media Type' in resp, resp
        assert marker not in messages(), marker
    # Duplicate declared type, even the legal one twice.
    st, resp = post(
        b'POST /api/post HTTP/1.1\r\nHost: x\r\n'
        b'Content-Type: '
        b'application/x-www-form-urlencoded\r\n'
        b'Content-Type: '
        b'application/x-www-form-urlencoded\r\n',
        'duplicate-type-must-not-land')
    assert st == 415, (st, resp)
    assert 'duplicate-type-must-not-land' not in messages()

    # Legal shapes land: absent (legacy), bare form type
    # (the PAGE fetch), and form type with charset.
    for head, marker in [
            (b'POST /api/post HTTP/1.1\r\nHost: x\r\n',
             'absent-type-lands'),
            (b'POST /api/post HTTP/1.1\r\nHost: x\r\n'
             b'Content-Type: '
             b'application/x-www-form-urlencoded\r\n',
             'form-type-lands'),
            (b'POST /api/post HTTP/1.1\r\nHost: x\r\n'
             b'Content-Type: '
             b'application/x-www-form-urlencoded; '
             b'charset=utf-8\r\n',
             'form-charset-lands')]:
        st, resp = post(head, marker)
        assert st == 200, (marker, st, resp)
        assert marker in messages(), marker

    # Reads keep their contract whatever they declare.
    resp = raw(b'GET /api/rooms HTTP/1.1\r\nHost: x\r\n'
               b'Content-Type: application/json\r\n'
               b'\r\n')
    assert int(resp.split(' ', 2)[1]) == 200, resp

    print('api12-post-content-type-ok')
finally:
    srv.send_signal(signal.SIGTERM)
