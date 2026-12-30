#!/usr/bin/env python3
"""api-10 guard: every response carries a Date header.

RFC 9110 6.6.1: an origin server MUST send Date in all
responses. This server sent none, so clients/caches had no
origin timestamp. This guard pins the repaired contract at
the HTTP boundary: 200, 404 and 405 each carry exactly one
IMF-fixdate Date close to the real clock, so the single
response formatter covers success and error alike.
"""
import os, re, socket, subprocess, time, signal
from datetime import datetime, timezone
from email.utils import parsedate_to_datetime
DB = '/tmp/api10-date-header.db'; PORT = 18210
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
IMF = re.compile(r'^(Mon|Tue|Wed|Thu|Fri|Sat|Sun), '
                 r'\d{2} (Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec) '
                 r'\d{4} \d{2}:\d{2}:\d{2} GMT$')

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

def expect_date(method, path, want_status, body=b''):
    before = datetime.now(timezone.utc)
    status, headers, payload = raw(method, path, body)
    after = datetime.now(timezone.utc)
    assert status == want_status, (method, path, status, payload)
    dates = headers.get('date')
    assert dates is not None and len(dates) == 1, \
        (method, path, headers)
    assert IMF.match(dates[0]), (method, path, dates)
    sent = parsedate_to_datetime(dates[0])
    assert sent.tzinfo is not None, dates
    drift = max(abs((sent - before).total_seconds()),
                abs((sent - after).total_seconds()))
    assert drift <= 120, (method, path, dates, before, after)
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

    expect_date('GET', '/api/rooms', 200)
    expect_date('GET', '/', 200)
    expect_date('GET', '/nope', 404)
    expect_date('POST', '/api/messages?room=agi-lab', 405)
    expect_date('GET', '/api/post', 405)

    print('api10-date-header-ok')
finally:
    srv.send_signal(signal.SIGTERM)
