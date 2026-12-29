import os, socket, sqlite3, subprocess, time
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
    # Slow reader, tiny receive buffer: server socket buffer fills, a
    # single write() returns a partial count (~65533B via ngrok) and
    # SO_SNDTIMEO fires. send_resp must write_all/retry, not truncate.
    s=socket.socket(); s.setsockopt(socket.SOL_SOCKET,socket.SO_RCVBUF,4096)
    s.settimeout(30); s.connect(('127.0.0.1',18101))
    s.sendall(b'GET /api/messages?room=lab HTTP/1.1\r\nHost: x\r\n\r\n')
    time.sleep(6)
    raw=b''
    while True:
        chunk=s.recv(4096)
        if not chunk: break
        raw+=chunk
    s.close()
    head,body=raw.split(b'\r\n\r\n',1)
    declared=int([l for l in head.split(b'\r\n') if l.lower().startswith(b'content-length')][0].split(b':')[1])
    assert declared==len(body), (declared,len(body))
    assert len(body)>65536, len(body)
    text=body.decode()
    assert '#250 api-01: msg250' in text, text[-200:]
    assert '#51 api-01: msg51' in text
    assert '#50 api-01' not in text
    print('latest-messages-ok',len(body))
finally:
    srv.terminate()
