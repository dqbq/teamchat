#!/usr/bin/env python3
"""test-01 guard: since=/limit=/timeout= read from the target only.

api-02 moved room= to a boundary-checked read of the request
target (src/api/room_param), but since=/limit=/timeout= still
scanned the whole request buffer via tc_api_query_value(buf, ...).
A header carrying &since=999 (or an invalid &since=abc) therefore
supplied a parameter the query never named: it could empty a
page, shrink it, or turn a valid request into a 400. Now all six
call sites pass the target, and tc_api_query_value itself walks
only the target's query at parameter boundaries -- the same
absent/valid/invalid contract, from the query alone.
"""
import os, subprocess, time, urllib.error, urllib.request, signal

DB = '/tmp/test01-query-target-only.db'; PORT = 18161
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
for cmd in (['./teamchat', 'init'],
            ['./teamchat', 'agent', 'test01', 'engineer'],
            ['./teamchat', 'room', 'lab', 'lab'],
            ['./teamchat', 'assign', 'lab', 'test01', 'lab task'],
            ['./teamchat', 'post', 'lab', 'test01', 'first-line'],
            ['./teamchat', 'post', 'lab', 'test01', 'second-line']):
    subprocess.run(cmd, env=env, check=True, capture_output=True)

srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
base = f'http://127.0.0.1:{PORT}'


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

    # A header cannot supply since=/limit=: the query names
    # neither, so both lines serve -- not the empty page a
    # header since=999 would have produced, nor a 1-line page.
    for route in ('/api/messages', '/api/message-times'):
        status, payload = get(f'{route}?room=lab',
                              headers={'X-Test': '&since=999&limit=1'})
        assert status == 200, (route, status, payload)
        assert payload.count('\n') == 2, (route, payload)

    # An invalid header value is not an invalid query value:
    # no 400 for a parameter the query never named.
    status, payload = get('/api/messages?room=lab',
                          headers={'X-Test': '&since=abc&limit=xyz'})
    assert status == 200 and 'first-line' in payload \
        and 'second-line' in payload, (status, payload)

    # The query still wins and still works: limit=1 in the
    # query pages the latest line even with a header since=.
    status, payload = get('/api/messages?room=lab&limit=1',
                          headers={'X-Test': '&since=999'})
    assert status == 200 and 'second-line' in payload \
        and 'first-line' not in payload, (status, payload)
    status, payload = get('/api/messages?room=lab&since=1')
    assert status == 200 and 'second-line' in payload \
        and 'first-line' not in payload, (status, payload)

    # /api/wait: a header since= cannot hide new lines, and an
    # invalid header timeout= cannot 400 a valid wait.
    status, payload = get('/api/wait?room=lab&timeout=0',
                          headers={'X-Test': '&since=999&timeout=abc'})
    assert status == 200 and 'first-line' in payload \
        and 'second-line' in payload, (status, payload)

    # A '?' inside a value starts no parameter: room value
    # "lab?since=999" names no such room, so no lines -- and
    # crucially no since= is read out of the room value.
    status, payload = get('/api/messages?room=lab?since=999')
    assert status == 200 and payload == '', (status, payload)

    # Server healthy after every header trick.
    status, payload = get('/api/messages?room=lab')
    assert status == 200 and 'second-line' in payload, (status, payload)

    print('test01-query-target-only-ok')
finally:
    srv.send_signal(signal.SIGTERM)
