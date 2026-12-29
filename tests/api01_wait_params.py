#!/usr/bin/env python3
"""api-01 guard: /api/wait strict since/timeout contract over HTTP.

The wait handler used atol/atoi+strstr: since=-1/abc silently
became 0 (whole history resent), timeout=abc silently became 0
(busy loop), and xsince= could masquerade as since=. Now the
src/api/wait_params parser decides, query values are read at a
parameter boundary, and invalid input is a 400 with no message
lines -- the same contract /api/messages already has. Valid
behaviour is unchanged: absent since=0, absent timeout=20,
timeout clamped to 25, ready data returns at once.
"""
import os, subprocess, time, urllib.error, urllib.parse, urllib.request, signal

DB = '/tmp/api01-wait-params.db'; PORT = 18152
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
for cmd in (['./teamchat', 'init'],
            ['./teamchat', 'agent', 'api01', 'engineer'],
            ['./teamchat', 'room', 'lab', 'lab'],
            ['./teamchat', 'assign', 'lab', 'api01', 'wait params'],
            ['./teamchat', 'post', 'lab', 'api01', 'first'],
            ['./teamchat', 'post', 'lab', 'api01', 'second']):
    subprocess.run(cmd, env=env, check=True, capture_output=True)

srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
base = f'http://127.0.0.1:{PORT}'


def get(path, timeout=10):
    t0 = time.time()
    try:
        with urllib.request.urlopen(base + path, timeout=timeout) as r:
            return r.status, r.read().decode(), time.time() - t0
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode(), time.time() - t0


try:
    for _ in range(50):
        try:
            status, payload, _ = get('/api/rooms', timeout=1)
            if status == 200 and 'lab' in payload:
                break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError('teamserver did not come up')

    # Valid cursor still returns only newer lines, at once.
    status, payload, elapsed = get('/api/wait?room=lab&since=1&timeout=5')
    assert status == 200 and payload.strip() == '#2 api01: second', (status, payload)
    assert elapsed < 2, elapsed

    # Absent since defaults to 0: whole room, ready at once even
    # with the default 20s timeout not given.
    status, payload, elapsed = get('/api/wait?room=lab&timeout=0')
    assert status == 200 and '#1 api01: first' in payload, (status, payload)
    assert '#2 api01: second' in payload, payload

    # xsince= must not masquerade as since=: cursor stays absent.
    status, payload, _ = get('/api/wait?room=lab&xsince=999&timeout=0')
    assert status == 200 and '#1 api01: first' in payload, (status, payload)

    # Invalid since/timeout: 400, exact body, no message lines,
    # and no long wait before rejecting.
    for q in ('since=-1&timeout=0', 'since=abc&timeout=0',
              'since=1x&timeout=0', 'since=99999999999999999999&timeout=0',
              'since=' + '9' * 40 + '&timeout=0',
              'since=2&timeout=-5', 'since=2&timeout=abc',
              'since=2&timeout=5s'):
        status, payload, elapsed = get('/api/wait?room=lab&' + q)
        assert status == 400, (q, status, payload)
        assert payload == 'invalid wait params\n', (q, repr(payload))
        assert elapsed < 2, (q, elapsed)

    # Server healthy after every rejection; valid wait still works.
    status, payload, _ = get('/api/wait?room=lab&since=2&timeout=0')
    assert status == 200 and payload == '', (status, payload)

    print('api01-wait-params-ok')
finally:
    srv.send_signal(signal.SIGTERM)
