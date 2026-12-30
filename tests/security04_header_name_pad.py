#!/usr/bin/env python3
"""Padded header-name refusal regression (security-04).

Whitespace between a field name and its colon ("Content-
Length : 5") is a parser disagreement: this server's scans
require the colon immediately after the name, while a proxy
may trim the pad and honour the header. RFC 9112 requires
rejection, so it must be a truthful 400 before any handler,
with nothing landing. Pad after the colon, a colon inside a
value, normal posts and normal GETs still work. Header-shape
integrity only -- no auth claim, owner impersonation remains
unsolved.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18196
DB = "/tmp/teamchat-security04-header-name-pad.db"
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
        {"room": "lab", "agent": "security-04", "body": marker}).encode()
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

    # Padded field names: 400 each, nothing lands. The padded
    # Content-Length rides beside the real one: a trimming
    # proxy would frame by the padded value, this server by
    # the real one -- exactly the disagreement refused.
    for line, marker in [
            (b"X-A : 1\r\n", "sp-name-pad-must-not-land"),
            (b"X-A\t: 1\r\n", "htab-name-pad-must-not-land"),
            (b"Content-Length : 5\r\n", "cl-name-pad-must-not-land")]:
        st, marker = post_raw(line, marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # A padded name on a GET route is also refused, and a
    # normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost : x\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Pad after the colon and a colon inside the value are
    # legal and land.
    st, marker = post_raw(b"X-A:  b : c\r\n",
                          "pad-after-colon-lands")
    assert st == 200, st
    assert marker in messages()

    print("security04-header-name-pad-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
