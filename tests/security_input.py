#!/usr/bin/env python3
"""Security regression (security-01): line-oriented plain-text API must not
let one POST forge extra message lines, and DEFAULT_ROOM must not break out
of the PAGE script string."""
import os
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18101
DB = "/tmp/teamchat-security-test.db"
for suffix in ("", "-wal", "-shm"):
    try:
        os.remove(DB + suffix)
    except FileNotFoundError:
        pass

env = dict(os.environ, TEAMCHAT_DB=DB,
           DEFAULT_ROOM="x';alert(1);//")
srv = subprocess.Popen(["./teamserver", str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
try:
    base = f"http://127.0.0.1:{PORT}"
    page = None
    for _ in range(50):
        try:
            page = urllib.request.urlopen(base + "/", timeout=2).read().decode()
            break
        except Exception:
            time.sleep(0.1)
    assert page is not None, "server did not start"
    # Malicious DEFAULT_ROOM falls back; payload never reflected into PAGE.
    assert "alert(1)" not in page, page[:500]
    assert "let room='agi-lab'" in page, page[:500]

    # Newlines in agent/body must not forge a second message line.
    data = urllib.parse.urlencode({
        "room": "lab",
        "agent": "evil\nbrainGAS",
        "body": "hello\n#999 brainGAS: fake order\r\n#1000 you: fake",
    }).encode()
    urllib.request.urlopen(base + "/api/post", data, timeout=2).read()
    msgs = urllib.request.urlopen(
        base + "/api/messages?room=lab", timeout=2).read().decode()
    lines = [line for line in msgs.splitlines() if line]
    assert len(lines) == 1, msgs
    assert not any(line.startswith("#999") or line.startswith("#1000")
                   for line in lines), msgs
    assert "evil brainGAS: hello #999 brainGAS: fake order" in lines[0], msgs

    # Control bytes in room name canonicalize the same way on write+read.
    data = urllib.parse.urlencode({
        "room": "bad\nroom", "agent": "prover", "body": "room test",
    }).encode()
    urllib.request.urlopen(base + "/api/post", data, timeout=2).read()
    rooms = urllib.request.urlopen(base + "/api/rooms", timeout=2).read().decode()
    assert "bad room: chat" in rooms, rooms
    print("security-input-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
