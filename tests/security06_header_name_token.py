#!/usr/bin/env python3
"""Non-token field-name refusal regression (security-06).

A field name is a token (RFC 9110 tchar only). A name with
SP inside it, a separator such as @ or (), or obs-text bytes
passed every earlier header guard: this server's scans skip
the line while a proxy may reject, drop or normalise it. It
must be a truthful 400 before any handler, with nothing
landing. Normal posts, normal GETs, tchar names and free
value bytes still work. Header-shape integrity only -- no
auth claim, owner impersonation remains unsolved.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18198
DB = "/tmp/teamchat-security06-header-name-token.db"
BASE = f"http://127.0.0.1:{PORT}"
for suffix in ("", "-wal", "-shm"):
    try:
        os.remove(DB + suffix)
    except FileNotFoundError:
        pass

env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop("TEAMCHAT_OWNER_TOKEN", None)
srv = subprocess.Popen(["./teamserver", str(PORT)], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def messages():
    return urllib.request.urlopen(
        BASE + "/api/messages?room=lab", timeout=5).read().decode()


def raw(request):
    s = socket.create_connection(("127.0.0.1", PORT), timeout=5)
    try:
        s.sendall(request)
        s.shutdown(socket.SHUT_WR)
        out = b""
        while True:
            part = s.recv(4096)
            if not part:
                break
            out += part
        return out.decode(errors="replace")
    finally:
        s.close()


def status_of(resp):
    return int(resp.split(" ", 2)[1])


def post_raw(extra_head, marker):
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-06", "body": marker}).encode()
    head = (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
            b"Content-Length: " + str(len(payload)).encode() + b"\r\n"
            + extra_head + b"\r\n")
    return status_of(raw(head + payload)), marker


try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms", timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Non-token field names: 400 each, nothing lands.
    for line, marker in [
            (b"Bad Name: x\r\n", "space-name-must-not-land"),
            (b"X@Y: x\r\n", "at-name-must-not-land"),
            (b"X(Y): x\r\n", "paren-name-must-not-land"),
            (b"X-\xc3\xa9: x\r\n", "obs-text-name-must-not-land")]:
        st, marker = post_raw(line, marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # A non-token name on a GET route is also refused, and a
    # normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Bad Name: x\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Tchar names and free value bytes are legal and land.
    st, marker = post_raw(
        b"X-A_1.test~ok: (a b) @ [x]\r\n",
        "valid-token-name-lands")
    assert st == 200, st
    assert marker in messages()

    print("security06-header-name-token-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
