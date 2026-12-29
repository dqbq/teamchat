#!/usr/bin/env python3
"""api-01 regression: /api/messages?since=N incremental cursor."""
import os, subprocess, time, urllib.request, urllib.parse, signal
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
    neg=urllib.request.urlopen(base+'/api/messages?room=lab&since=-9').read().decode()
    assert '#1 api01: msg 1' in neg, neg
    print('messages-since-ok')
finally:
    srv.send_signal(signal.SIGTERM)
