#!/usr/bin/env python3
"""Missing/duplicate/empty Host refusal regression (security-08).

RFC 9112 requires exactly one non-empty Host on HTTP/1.1.
Nothing judged it: no Host, two Host lines, or an empty Host
still served -- and a POST in those shapes landed -- while a
proxy routes by the Host it sees or rejects the request. It
must be a truthful 400 before any handler, with nothing
landing. HTTP/1.0 without Host still works, a single Host in
any name case lands, and normal traffic is unchanged.
Header-shape integrity only -- no auth claim, owner
impersonation remains unsolved.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18208
DB = "/tmp/teamchat-security08-host-header.db"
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


def post_head(head, marker):
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-08", "body": marker}).encode()
    request = (head + b"Content-Length: "
               + str(len(payload)).encode() + b"\r\n\r\n" + payload)
    return status_of(raw(request)), marker


try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms", timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Bad Host shapes: 400 each, nothing lands.
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\n",
             "missing-host-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nX-Host: x\r\n",
             "x-host-only-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\nHost: x\r\n",
             "duplicate-host-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\nHost: y\r\n",
             "differing-hosts-must-not-land"),
            (b"POST /api/post HTTP/1.0\r\nHost: x\r\nHost: y\r\n",
             "http10-duplicate-host-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost:\r\n",
             "empty-host-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost:   \r\n",
             "blank-host-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: a b\r\n",
             "spaced-host-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 400, (head, st)
        assert marker not in messages()

    # A missing Host on a GET route is also refused, and a
    # normal GET (urllib sends Host) still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Legal shapes land: HTTP/1.1 with one Host (any name
    # case), HTTP/1.0 with or without Host.
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-http11-host-lands"),
            (b"POST /api/post HTTP/1.1\r\nHOST: x:1234\r\n",
             "valid-uppercase-host-lands"),
            (b"POST /api/post HTTP/1.0\r\n",
             "valid-http10-no-host-lands"),
            (b"POST /api/post HTTP/1.0\r\nHost: x\r\n",
             "valid-http10-host-lands")]:
        st, marker = post_head(head, marker)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security08-host-header-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
