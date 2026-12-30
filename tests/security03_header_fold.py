#!/usr/bin/env python3
"""Obs-fold header continuation refusal regression (security-03).

A header line beginning with SP/HTAB is obsolete line folding:
some parsers unfold it into the previous header's value, others
treat it as a separate header, and this server's line-start
scans do not see a name hidden behind leading pad. That parser
disagreement must be a truthful 400 before any handler, with
nothing landing. SP/HTAB inside a header value, normal posts
and normal GETs still work. Header-shape integrity only -- no
auth claim, owner impersonation remains unsolved.
"""
import os
import socket
import subprocess
import urllib.parse
import urllib.request

PORT = 18195
DB = "/tmp/teamchat-security03-header-fold.db"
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
        {"room": "lab", "agent": "security-03", "body": marker}).encode()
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

    # Folded continuation lines: 400 each, nothing lands.
    for line, marker in [
            (b"X-A: 1\r\n 2\r\n", "sp-fold-must-not-land"),
            (b"X-A: 1\r\n\t2\r\n", "htab-fold-must-not-land"),
            (b" X-A: 1\r\n", "padded-header-must-not-land")]:
        st, marker = post_raw(line, marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # A folded line on a GET route is also refused, and a
    # normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"X-A: 1\r\n folded\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # SP/HTAB inside a header value are legal and land.
    st, marker = post_raw(b"X-A:\ta b\tc\r\n",
                          "space-tab-in-value-lands")
    assert st == 200, st
    assert marker in messages()

    print("security03-header-fold-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
