#!/usr/bin/env python3
"""api-02 guard: room= boundary contract on every room route.

The four room-scoped GET handlers (/api/wait, /api/messages,
/api/message-times, /api/tasks) used to strstr the whole request
buffer for "room=": xroom=lab masqueraded as room=, a header
containing room= could pick the room, and an over-long room was
silently truncated to a prefix. Now src/api/room_param reads
only the target query at a parameter boundary: xroom= is
absent (default room), empty room= keeps the default, the first
room= wins, encoded values still decode, and an over-long room
is a 400 "invalid room param" with no lines -- the same
absent/valid/invalid contract since/limit/timeout already use.
"""
import os, subprocess, time, urllib.error, urllib.request, signal

DB = '/tmp/api02-room-param.db'; PORT = 18153
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
for cmd in (['./teamchat', 'init'],
            ['./teamchat', 'agent', 'api02', 'engineer'],
            ['./teamchat', 'room', 'lab', 'lab'],
            ['./teamchat', 'room', 'other', 'other'],
            ['./teamchat', 'assign', 'lab', 'api02', 'lab task'],
            ['./teamchat', 'assign', 'other', 'api02', 'other task'],
            ['./teamchat', 'post', 'lab', 'api02', 'lab-only'],
            ['./teamchat', 'post', 'other', 'api02', 'other-only']):
    subprocess.run(cmd, env=env, check=True, capture_output=True)

srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
base = f'http://127.0.0.1:{PORT}'

# route -> (query suffix that keeps it fast, lab marker)
ROUTES = [('/api/messages', '', 'lab-only'),
          ('/api/message-times', '', '#1 '),
          ('/api/tasks', '', 'lab task'),
          ('/api/wait', '&timeout=0', 'lab-only')]


def get(path, headers=None):
    req = urllib.request.Request(base + path, headers=headers or {})
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.status, r.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()


try:
    for _ in range(50):
        try:
            status, payload = get('/api/rooms')
            if status == 200 and 'lab' in payload:
                break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    for route, extra, marker in ROUTES:
        # Valid room= still serves that room.
        status, payload = get(f'{route}?room=lab{extra}')
        assert status == 200 and marker in payload, (route, status, payload)
        assert 'other' not in payload, (route, payload)

        # xroom= must not masquerade: absent -> default agi-lab,
        # which is empty, so no lab/other lines at all.
        status, payload = get(f'{route}?xroom=lab{extra}')
        assert status == 200 and payload == '', (route, status, payload)

        # xroom= before a real room= does not shadow it.
        status, payload = get(f'{route}?xroom=other&room=lab{extra}')
        assert status == 200 and marker in payload, (route, status, payload)
        assert 'other' not in payload, (route, payload)

        # Duplicate room=: first wins.
        status, payload = get(f'{route}?room=lab&room=other{extra}')
        assert status == 200 and marker in payload, (route, status, payload)
        assert 'other' not in payload, (route, payload)

        # Empty and absent room= keep the default room.
        for q in ('room=', ''):
            status, payload = get(f'{route}?{q}{extra}')
            assert status == 200 and payload == '', (route, q, status, payload)

        # Encoded value still decodes (%6c = 'l').
        status, payload = get(f'{route}?room=%6cab{extra}')
        assert status == 200 and marker in payload, (route, status, payload)

        # Over-long room (128 raw chars, buffer is 128): 400 with
        # the exact body, never a truncated-prefix lookup.
        status, payload = get(f"{route}?room={'a' * 128}{extra}")
        assert status == 400, (route, status, payload)
        assert payload == 'invalid room param\n', (route, repr(payload))

    # A header carrying room= cannot pick the room: the query is
    # the only source, so this serves the empty default room.
    status, payload = get('/api/messages',
                          headers={'X-Test': '&room=lab'})
    assert status == 200 and payload == '', (status, payload)

    # Server healthy after every rejection.
    status, payload = get('/api/messages?room=lab')
    assert status == 200 and 'lab-only' in payload, (status, payload)

    print('api02-room-param-ok')
finally:
    srv.send_signal(signal.SIGTERM)
