import os, sqlite3, subprocess, time, urllib.request
db='/tmp/latest-messages.db'
for suf in ('','-wal','-shm'):
    try: os.remove(db+suf)
    except FileNotFoundError: pass
env=dict(os.environ, TEAMCHAT_DB=db)
subprocess.run(['./teamchat','init'],env=env,check=True,capture_output=True)
con=sqlite3.connect(db)
con.execute("INSERT INTO agents(id,name,role) VALUES(1,'api-01','engineer')")
con.execute("INSERT INTO rooms(id,name,topic) VALUES(1,'lab','x')")
for i in range(1,251):
    con.execute("INSERT INTO messages(id,room_id,agent_id,body) VALUES(?,?,?,?)",(i,1,1,f"msg{i} "+'x'*900))
con.commit(); con.close()
srv=subprocess.Popen(['./teamserver','18101'],env=env)
try:
    time.sleep(1)
    body=urllib.request.urlopen('http://127.0.0.1:18101/api/messages?room=lab',timeout=5).read().decode()
    assert len(body)>65536, len(body)
    assert '#250 api-01: msg250' in body, body[-200:]
    assert '#51 api-01: msg51' in body
    assert '#50 api-01' not in body
    print('latest-messages-ok',len(body))
finally:
    srv.terminate()
