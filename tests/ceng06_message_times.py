#!/usr/bin/env python3
"""c-eng-06 regression: GET /api/message-times date-data wiring.

The day-divider gate (design-09 #899): messages.created exists in
UTC but /api/messages carries no date, so no divider could group
by day without faking one. This endpoint serves "#<id> <iso-utc>"
lines under the same since/limit contract as /api/messages
(absent = latest 200, since = id>since ascending, limit alone =
latest N, invalid = 400 with no lines). A stored timestamp that
fails strict validation is omitted, never repaired. The golden
/api/messages bytes are untouched."""
import os, re, sqlite3, subprocess, time, urllib.request, urllib.error, signal
DB = '/tmp/ceng06-message-times.db'; PORT = 18137
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
subprocess.run(['./teamchat', 'init'], env=env, check=True, capture_output=True)
subprocess.run(['./teamchat', 'agent', 'ceng06', 'engineer'], env=env, check=True, capture_output=True)
subprocess.run(['./teamchat', 'room', 'lab', 'lab'], env=env, check=True, capture_output=True)
# assign makes ceng06 a room member; CLI post refuses non-members
subprocess.run(['./teamchat', 'assign', 'lab', 'ceng06', 'time check'],
               env=env, check=True, capture_output=True)
for i in range(1, 6):
    subprocess.run(['./teamchat', 'post', 'lab', 'ceng06', f'msg {i}'],
                   env=env, check=True, capture_output=True)
# Known stored times across a UTC midnight, one malformed, one NULL:
# the endpoint must serve the real ones exactly and omit the rest.
con = sqlite3.connect(DB)
con.executemany('UPDATE messages SET created=? WHERE id=?', [
    ('2026-12-29 23:59:59', 1),
    ('2026-12-30 00:00:01', 2),
    ('garbage', 3),
    (None, 4),
    ('2026-12-30 04:35:46', 5),
])
con.commit(); con.close()
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env)
try:
    base = f'http://127.0.0.1:{PORT}'
    for _ in range(50):
        try: urllib.request.urlopen(base + '/api/rooms', timeout=1); break
        except Exception: time.sleep(0.1)
    body = urllib.request.urlopen(base + '/api/message-times?room=lab').read().decode()
    assert body == ('#1 2026-12-29T23:59:59Z\n'
                    '#2 2026-12-30T00:00:01Z\n'
                    '#5 2026-12-30T04:35:46Z\n'), repr(body)
    # since cursor: id>since ascending, malformed rows stay omitted
    since = urllib.request.urlopen(
        base + '/api/message-times?room=lab&since=1&limit=2').read().decode()
    assert since == '#2 2026-12-30T00:00:01Z\n', repr(since)
    empty = urllib.request.urlopen(
        base + '/api/message-times?room=lab&since=5').read().decode()
    assert empty == '', repr(empty)
    # limit alone: latest N rows, still ascending on the wire
    latest = urllib.request.urlopen(
        base + '/api/message-times?room=lab&limit=1').read().decode()
    assert latest == '#5 2026-12-30T04:35:46Z\n', repr(latest)
    # unknown room: empty, like /api/messages; no invented times
    none = urllib.request.urlopen(
        base + '/api/message-times?room=nope').read().decode()
    assert none == '', repr(none)
    # invalid pagination is not absent: 400, no time lines
    for bad in ('since=-1', 'since=2x', 'limit=abc', 'limit=-5'):
        try:
            got = urllib.request.urlopen(
                base + '/api/message-times?room=lab&' + bad).read().decode()
            raise AssertionError((bad, got))
        except urllib.error.HTTPError as e:
            assert e.code == 400, (bad, e.code)
            assert '#' not in e.read().decode(), bad
    # wrong method on a known route is 405, not 404
    req = urllib.request.Request(base + '/api/message-times?room=lab',
                                 data=b'x=1', method='POST')
    try:
        urllib.request.urlopen(req).read()
        raise AssertionError('POST /api/message-times accepted')
    except urllib.error.HTTPError as e:
        assert e.code == 405, e.code
    # /api/messages shape unchanged: no date leaked into golden lines
    msgs = urllib.request.urlopen(base + '/api/messages?room=lab').read().decode()
    assert '#1 ceng06: msg 1' in msgs and '#5 ceng06: msg 5' in msgs, msgs
    assert not re.search(r'\d{4}-\d{2}-\d{2}T', msgs), msgs
    print('ceng06-message-times-ok')
finally:
    srv.send_signal(signal.SIGTERM)
