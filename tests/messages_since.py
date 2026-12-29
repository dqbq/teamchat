#!/usr/bin/env python3
"""api-01 regression: /api/messages?since=N&limit=M pagination wiring.

Contract (api-02 #443/#515): absent since/limit = latest 200 as
before; valid since = id>since ascending, limit clamps 1..200;
limit alone = latest N; invalid since/limit = HTTP 400 with no
message lines, never a silent default page."""
import os, subprocess, time, urllib.request, urllib.parse, urllib.error, signal
DB='/tmp/messages-since.db'; PORT=18131
for suf in ('','-wal','-shm'):
    try: os.remove(DB+suf)
    except FileNotFoundError: pass
env=dict(os.environ, TEAMCHAT_DB=DB)
subprocess.run(['./teamchat','init'],env=env,check=True,capture_output=True)
subprocess.run(['./teamchat','agent','api01','engineer'],env=env,check=True,capture_output=True)
subprocess.run(['./teamchat','room','lab','lab'],env=env,check=True,capture_output=True)
subprocess.run(['./teamchat','assign','lab','api01','test'],env=env,check=True,capture_output=True)
for i in range(1,6):
    subprocess.run(['./teamchat','post','lab','api01',f'msg {i}'],env=env,check=True,capture_output=True)
srv=subprocess.Popen(['./teamserver',str(PORT)],env=env)
try:
    base=f'http://127.0.0.1:{PORT}'
    for _ in range(50):
        try: urllib.request.urlopen(base+'/api/rooms',timeout=1); break
        except Exception: time.sleep(0.1)
    allm=urllib.request.urlopen(base+'/api/messages?room=lab').read().decode()
    assert '#1 api01: msg 1' in allm and '#5 api01: msg 5' in allm, allm
    since=urllib.request.urlopen(base+'/api/messages?room=lab&since=3').read().decode()
    assert '#3' not in since and '#4 api01: msg 4' in since and '#5 api01: msg 5' in since, since
    assert since.index('#4') < since.index('#5'), since
    empty=urllib.request.urlopen(base+'/api/messages?room=lab&since=5').read().decode()
    assert empty=='', repr(empty)
    # limit with since: oldest unseen first, cursor advances by last id
    page=urllib.request.urlopen(base+'/api/messages?room=lab&since=1&limit=2').read().decode()
    assert '#2 api01: msg 2' in page and '#3 api01: msg 3' in page, page
    assert '#1' not in page and '#4' not in page and '#5' not in page, page
    assert page.index('#2') < page.index('#3'), page
    nxt=urllib.request.urlopen(base+'/api/messages?room=lab&since=3&limit=2').read().decode()
    assert '#4 api01: msg 4' in nxt and '#5 api01: msg 5' in nxt and '#3' not in nxt, nxt
    # limit alone: latest N, still ascending on the wire
    latest=urllib.request.urlopen(base+'/api/messages?room=lab&limit=2').read().decode()
    assert '#4 api01: msg 4' in latest and '#5 api01: msg 5' in latest, latest
    assert '#3' not in latest and latest.index('#4') < latest.index('#5'), latest
    # limit clamps: 0 -> 1, huge -> 200 (all five here)
    one=urllib.request.urlopen(base+'/api/messages?room=lab&limit=0').read().decode()
    assert '#5 api01: msg 5' in one and '#4' not in one, one
    clamped=urllib.request.urlopen(base+'/api/messages?room=lab&since=0&limit=999').read().decode()
    assert '#1 api01: msg 1' in clamped and '#5 api01: msg 5' in clamped, clamped
    # invalid is not absent: 400, no message lines, no default page
    for bad in ('since=-9','since=3x','since=99999999999999999999999',
                'limit=-1','limit=2x','since=1&limit=abc'):
        try:
            body=urllib.request.urlopen(base+'/api/messages?room=lab&'+bad).read().decode()
            raise AssertionError((bad,body))
        except urllib.error.HTTPError as e:
            assert e.code==400, (bad,e.code)
            assert 'api01: msg' not in e.read().decode(), bad
    print('messages-since-ok')
finally:
    srv.send_signal(signal.SIGTERM)
