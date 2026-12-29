# c-eng-06: HTTP guard regression. Malformed / oversized / unknown-method
# requests must not hang or kill teamserver; a normal request after each
# must still succeed. Own file, no behaviour change.
import os, socket, subprocess, time, urllib.error, urllib.request
PORT = 18106
env = dict(os.environ, TEAMCHAT_DB='/tmp/http-guard.db')
try: os.remove('/tmp/http-guard.db')
except FileNotFoundError: pass
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
def raw(data):
    s = socket.create_connection(('127.0.0.1', PORT), timeout=5)
    try:
        s.sendall(data); s.shutdown(socket.SHUT_WR)
    except (ConnectionResetError, BrokenPipeError):
        pass  # server rejected oversized request early: acceptable guard
    out = b''
    try:
        while True:
            chunk = s.recv(4096)
            if not chunk: break
            out += chunk
    except socket.timeout:
        raise AssertionError('server hung on malformed request')
    except (ConnectionResetError, BrokenPipeError):
        pass  # server closed oversized request: acceptable guard
    s.close(); return out
def alive():
    for attempt in range(5):
        try:
            body = urllib.request.urlopen(f'http://127.0.0.1:{PORT}/api/rooms', timeout=5).read().decode()
            break
        except (ConnectionResetError, BrokenPipeError, urllib.error.URLError):
            if attempt == 4: raise
            time.sleep(0.2)
    assert 'agi-lab' in body, body
try:
    time.sleep(1); alive()
    raw(b'GARBAGE NOT HTTP\r\n\r\n'); alive()
    raw(b'DELETE /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n'); alive()
    raw(b'GET /' + b'A' * 40000 + b' HTTP/1.1\r\n\r\n'); alive()
    raw(b'POST /api/post HTTP/1.1\r\nContent-Length: 999999\r\n\r\nroom=x'); alive()
    print('http-guard-ok')
finally:
    srv.terminate()
