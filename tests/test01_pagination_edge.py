#!/usr/bin/env python3
"""test-01 guard: pagination invalid->400 edge contract (api-01 #537).

messages_since.py pins the main since/limit paths and six invalid
cases. This guard pins the edges around them so parser/server drift
cannot silently change the contract:

- empty value (since= / limit=) is ABSENT, not invalid: the parser
  header defines "" as absent, so it serves the default page;
- encoded space, plus sign, decimal point and hex prefix are junk,
  not numbers: 400, exact error body, no message lines;
- limit overflow is invalid exactly like since overflow;
- an over-long value is invalid whole, never parsed as a truncated
  prefix (39 leading zeros + 1 would be a valid small cursor if the
  server truncated it to fit its buffer);
- duplicate parameters: the first occurrence wins, so a later valid
  value cannot mask an earlier invalid one (and vice versa);
- a lookalike key (xsince=) does not masquerade as since=;
- leading zeros on a short value stay valid (since=0003, limit=0002).
"""
import os, subprocess, time, urllib.request, urllib.error, signal
DB = '/tmp/test01-pagination-edge.db'; PORT = 18141
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
subprocess.run(['./teamchat', 'init'], env=env, check=True, capture_output=True)
subprocess.run(['./teamchat', 'agent', 'test01', 'engineer'], env=env, check=True, capture_output=True)
subprocess.run(['./teamchat', 'room', 'lab', 'lab'], env=env, check=True, capture_output=True)
subprocess.run(['./teamchat', 'assign', 'lab', 'test01', 'test'], env=env, check=True, capture_output=True)
for i in range(1, 6):
    subprocess.run(['./teamchat', 'post', 'lab', 'test01', f'msg {i}'], env=env, check=True, capture_output=True)
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env)
try:
    base = f'http://127.0.0.1:{PORT}'
    for _ in range(50):
        try: urllib.request.urlopen(base + '/api/rooms', timeout=1); break
        except Exception: time.sleep(0.1)

    def get(query):
        return urllib.request.urlopen(base + '/api/messages?room=lab&' + query).read().decode()

    def get400(query):
        try:
            body = get(query)
        except urllib.error.HTTPError as e:
            assert e.code == 400, (query, e.code)
            err = e.read().decode()
            assert err == 'invalid pagination\n', (query, repr(err))
            assert 'test01: msg' not in err, query
            return
        raise AssertionError((query, body))

    # Valid controls: leading zeros are still plain digits.
    body = get('since=0003')
    assert '#4 test01: msg 4' in body and '#5 test01: msg 5' in body, body
    assert '#3' not in body, body
    body = get('limit=0002')
    assert '#4 test01: msg 4' in body and '#5 test01: msg 5' in body, body
    assert '#3' not in body, body

    # Empty value = absent (parser contract), default page served.
    for query in ('since=', 'limit=', 'since=&limit='):
        body = get(query)
        assert '#1 test01: msg 1' in body and '#5 test01: msg 5' in body, (query, body)

    # Lookalike key must not masquerade as the real parameter.
    body = get('xsince=abc')
    assert '#1 test01: msg 1' in body and '#5 test01: msg 5' in body, body

    # Duplicate parameter: first occurrence wins in both directions.
    get400('since=abc&since=1')
    body = get('since=4&since=abc')
    assert '#5 test01: msg 5' in body and '#4' not in body, body

    # Junk shapes are invalid, never coerced to a number.
    for bad in ('since=%20', 'since=+1', 'since=1.0', 'since=0x10',
                'limit=%20', 'limit=+2', 'limit=2.0',
                'limit=99999999999999999999999'):
        get400(bad)

    # Over-long value: invalid whole, no truncated-prefix parse.
    get400('since=' + '0' * 39 + '1')
    get400('limit=' + '0' * 39 + '2')

    print('test01-pagination-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
