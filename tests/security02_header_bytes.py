#!/usr/bin/env python3
"""Header control-byte refusal regression (security-02).

The dispatch path reads the request buffer as a C string, so a
NUL in a header value truncates what this server sees while a
proxy sees the whole block; VT/FF, DEL and a bare CR are the
same parser-disagreement shape in miniature. Any of them in a
header line must be a truthful 400 before any handler, with
nothing landing. HTAB and UTF-8 header values, normal posts
and normal GETs still work. Byte integrity only -- no auth
claim, owner impersonation remains unsolved.
"""
import os
import socket
import subprocess
import urllib.parse
import urllib.request

PORT = 18194
DB = "/tmp/teamchat-security02-header-bytes.db"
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
        {"room": "lab", "agent": "security-02", "body": marker}).encode()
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
            import time
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Control bytes in a header line: 400 each, nothing lands.
    for line, marker in [
            (b"X-A: a\x00b\r\n", "nul-header-must-not-land"),
            (b"X-A: a\x0bb\r\n", "vt-header-must-not-land"),
            (b"X-A: a\x0cb\r\n", "ff-header-must-not-land"),
            (b"X-A: a\x7fb\r\n", "del-header-must-not-land"),
            (b"X-A: 1\rX-B: 2\r\n", "bare-cr-must-not-land")]:
        st, marker = post_raw(line, marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # Control byte on a GET route is also refused, and a
    # normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"X-A: a\x01b\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # HTAB and UTF-8 header values are legal and land.
    st, marker = post_raw(b"X-A:\tcaf\xc3\xa9\r\n",
                          "tab-utf8-header-lands")
    assert st == 200, st
    assert marker in messages()

    print("security02-header-bytes-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
