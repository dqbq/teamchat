#!/usr/bin/env python3
"""api-13 guard: HEAD dispatches as GET, body suppressed.

HEAD on a GET route used to answer 405 Allow: GET.
Now it reaches the GET handler, returns the same
status and headers (Content-Length = the length the
GET body would have had) and no body bytes -- also
on error replies, since RFC 9110 9.3.2 forbids
content in any HEAD response. HEAD on the POST-only
post route stays 405 Allow: POST, OPTIONS (api-15
full list), bodyless, and
nothing lands. GET/POST are unchanged.
"""
import os, socket, subprocess, time, signal
import urllib.parse, urllib.request
DB = '/tmp/api13-head-method.db'; PORT = 18213
BASE = f'http://127.0.0.1:{PORT}'
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop('TEAMCHAT_OWNER_TOKEN', None)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)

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
        return out
    finally:
        s.close()

def split(resp):
    head, _, body = resp.partition(b'\r\n\r\n')
    status = int(head.split(b' ', 2)[1])
    headers = {}
    for line in head.split(b'\r\n')[1:]:
        name, _, value = line.partition(b':')
        headers[name.strip().lower()] = value.strip()
    return status, headers, body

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

    # Seed one message so the API body is non-trivial.
    payload = urllib.parse.urlencode(
        {'room': 'lab', 'agent': 'api-13',
         'body': 'head-seed'}).encode()
    st, _, _ = split(raw(
        b'POST /api/post HTTP/1.1\r\nHost: x\r\n'
        b'Content-Type: '
        b'application/x-www-form-urlencoded\r\n'
        b'Content-Length: '
        + str(len(payload)).encode()
        + b'\r\n\r\n' + payload))
    assert st == 200, st

    # HEAD == GET headers, zero body, on page and API.
    for target in (b'/', b'/api/rooms',
                   b'/api/messages?room=lab'):
        gst, gh, gbody = split(raw(
            b'GET ' + target
            + b' HTTP/1.1\r\nHost: x\r\n\r\n'))
        hst, hh, hbody = split(raw(
            b'HEAD ' + target
            + b' HTTP/1.1\r\nHost: x\r\n\r\n'))
        assert gst == 200 and gbody, (target, gst)
        assert hst == 200, (target, hst)
        assert hbody == b'', (target, hbody[:80])
        assert hh[b'content-length'] == \
            str(len(gbody)).encode(), (target, hh)
        assert hh[b'content-type'] == \
            gh[b'content-type'], (target, hh, gh)

    # Error replies to HEAD are bodyless too, with the
    # would-be Content-Length kept: unknown route 404,
    # POST-only route 405 Allow: POST, OPTIONS, no land.
    st, h, body = split(raw(
        b'HEAD /nope HTTP/1.1\r\nHost: x\r\n\r\n'))
    assert st == 404 and body == b'', (st, body)
    assert int(h[b'content-length']) > 0, h
    st, h, body = split(raw(
        b'HEAD /api/post HTTP/1.1\r\nHost: x\r\n\r\n'))
    assert st == 405 and body == b'', (st, body)
    assert h[b'allow'] == b'POST, OPTIONS', h

    # Near-miss method is not HEAD: lowercase head
    # keeps its 405 on a GET route.
    st, h, _ = split(raw(
        b'head /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n'))
    assert st == 405 and h[b'allow'] == \
        b'GET, HEAD, OPTIONS', (st, h)

    # GET still returns its body after all the HEADs.
    st, _, body = split(raw(
        b'GET /api/messages?room=lab HTTP/1.1\r\n'
        b'Host: x\r\n\r\n'))
    assert st == 200 and b'head-seed' in body, (st, body)

    print('api13-head-method-ok')
finally:
    srv.send_signal(signal.SIGTERM)
