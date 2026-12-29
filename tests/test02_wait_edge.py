#!/usr/bin/env python3
"""test-02 guard: /api/wait long-poll edges beyond the run.sh smoke.

run.sh already pins the happy path (empty body after timeout=1,
same-room wake returns the new line). This guard pins the edges it
does not, so a wait-handler refactor cannot silently change them:

- ready data returns at once even with a huge timeout, in
  /api/messages line format (reply parent kept), ascending;
- timeout=0 answers empty immediately instead of hanging, and
  invalid timeout/since are a 400 (strict contract, api-01);
- parameter order in the query does not matter;
- an unknown room answers empty and is NOT created by waiting;
- a message in another room neither leaks into nor wakes a wait
  on this room (isolation + full timeout still elapses).

Updated in the api-01 strict-wait slice, as this guard asked:
since/timeout parsing is now strict like /api/messages --
negative or non-numeric values are a 400 with no message
lines, never a silent since=0 history resend or timeout=0
busy loop.

No PAGE/golden change.
"""
import os, subprocess, threading, time, urllib.error, urllib.parse, urllib.request, signal

DB = '/tmp/test02-wait-edge.db'; PORT = 18145
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
for cmd in (['./teamchat', 'init'],
            ['./teamchat', 'agent', 'test02', 'engineer'],
            ['./teamchat', 'room', 'lab', 'lab'],
            ['./teamchat', 'room', 'other', 'other'],
            ['./teamchat', 'assign', 'lab', 'test02', 'wait edge'],
            ['./teamchat', 'assign', 'other', 'test02', 'wait edge'],
            ['./teamchat', 'post', 'lab', 'test02', 'first'],
            ['./teamchat', 'post', 'lab', 'test02', '@1', 'reply to first'],
            ['./teamchat', 'post', 'lab', 'test02', 'third'],
            ['./teamchat', 'post', 'other', 'test02', 'other-room secret']):
    subprocess.run(cmd, env=env, check=True, capture_output=True)

srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
base = f'http://127.0.0.1:{PORT}'


def get(path, timeout=10):
    t0 = time.time()
    try:
        with urllib.request.urlopen(base + path, timeout=timeout) as r:
            return r.status, r.headers, r.read().decode(), time.time() - t0
    except urllib.error.HTTPError as e:
        return e.code, e.headers, e.read().decode(), time.time() - t0


try:
    for _ in range(50):
        try:
            status, _, payload, _ = get('/api/rooms', timeout=1)
            if status == 200 and 'lab' in payload:
                break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    # Ready data: immediate, ascending, reply parent in line format,
    # other room's message never leaks in.
    status, headers, payload, elapsed = get(
        '/api/wait?room=lab&since=1&timeout=999')
    assert status == 200, (status, payload)
    assert elapsed < 2, elapsed  # huge timeout must not delay ready data
    assert '#2 >1 test02: reply to first' in payload, payload
    assert '#3 test02: third' in payload, payload
    assert '#1 ' not in payload, payload
    assert 'other-room secret' not in payload, payload
    assert payload.index('#2') < payload.index('#3'), payload
    assert headers.get_content_type() == 'text/plain', headers
    assert headers.get('X-Content-Type-Options') == 'nosniff', headers
    assert headers.get('Cache-Control') == 'no-store', headers

    # Parameter order does not matter.
    _, _, payload, elapsed = get('/api/wait?timeout=0&since=2&room=lab')
    assert payload.strip() == '#3 test02: third', payload
    assert elapsed < 2, elapsed

    # Nothing new: timeout=0 answers empty at once, never hangs.
    for q in ('since=3&timeout=0', 'since=999999&timeout=0'):
        status, headers, payload, elapsed = get('/api/wait?room=lab&' + q)
        assert status == 200 and payload == '', (q, status, payload)
        assert headers.get('Content-Length') == '0', (q, headers)
        assert elapsed < 2, (q, elapsed)

    # Strict since/timeout (api-01): negative or non-numeric is
    # a 400 with no message lines, like /api/messages -- never a
    # silent since=0 resend or timeout=0 busy loop.
    for q in ('since=3&timeout=-5', 'since=3&timeout=abc',
              'since=-1&timeout=0', 'since=abc&timeout=0'):
        status, headers, payload, elapsed = get('/api/wait?room=lab&' + q)
        assert status == 400, (q, status, payload)
        assert payload == 'invalid wait params\n', (q, repr(payload))
        assert elapsed < 2, (q, elapsed)

    # Unknown room: empty answer, and waiting does not create it.
    _, _, payload, elapsed = get(
        '/api/wait?room=no-such-room&since=0&timeout=0')
    assert payload == '' and elapsed < 2, (payload, elapsed)
    _, _, rooms, _ = get('/api/rooms')
    assert 'no-such-room' not in rooms, rooms

    # Cross-room post neither wakes nor leaks into a lab wait:
    # the full timeout still elapses and the body stays empty.
    result = {}

    def waiter():
        result['r'] = get('/api/wait?room=lab&since=3&timeout=1')

    t = threading.Thread(target=waiter)
    t.start()
    time.sleep(0.3)
    data = urllib.parse.urlencode(
        {'room': 'other', 'agent': 'test02',
         'body': 'cross-room must not wake'}).encode()
    urllib.request.urlopen(base + '/api/post', data, timeout=5).read()
    t.join(timeout=10)
    assert not t.is_alive(), 'wait request hung'
    status, _, payload, elapsed = result['r']
    assert status == 200 and payload == '', (status, payload)
    assert elapsed >= 0.85, elapsed  # not woken early by other room
    assert elapsed < 5, elapsed

    # Server still healthy after every edge above.
    status, _, payload, _ = get('/api/messages?room=lab')
    assert status == 200 and '#3 test02: third' in payload, payload
    assert 'cross-room must not wake' not in payload, payload

    print('test02-wait-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
