#!/usr/bin/env python3
"""Malformed request-line refusal regression (security-07).

Nothing judged the request line's own shape: a garbage,
missing or future version, an extra token, or doubled/HTAB
separators still served -- and a POST in those shapes landed
-- while a proxy may reject or normalise the same line. It
must be a truthful 400 before any handler, with nothing
landing. HTTP/1.0 and HTTP/1.1 normal traffic still works,
and method/target verdicts stay route_guard's (DELETE on a
known route is still 405, a control-byte target still 404).
Shape integrity only -- no auth claim, owner impersonation
remains unsolved.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18199
DB = "/tmp/teamchat-security07-request-line.db"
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


def post_line(line, marker):
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-07", "body": marker}).encode()
    head = (line + b"\r\nHost: x\r\n"
            b"Content-Length: " + str(len(payload)).encode() + b"\r\n"
            b"\r\n")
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

    # Malformed request lines: 400 each, nothing lands.
    for line, marker in [
            (b"POST /api/post GARBAGE", "garbage-version-must-not-land"),
            (b"POST /api/post", "missing-version-must-not-land"),
            (b"POST /api/post HTTP/9.9", "future-version-must-not-land"),
            (b"POST /api/post HTTP/1.1 JUNK", "extra-token-must-not-land"),
            (b"POST  /api/post HTTP/1.1", "double-sp-must-not-land"),
            (b"POST\t/api/post HTTP/1.1", "tab-sep-must-not-land")]:
        st, marker = post_line(line, marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # A malformed line on a GET route is also refused, and a
    # normal GET still serves.
    resp = raw(b"GET /api/rooms GARBAGE\r\nHost: x\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Method/target verdicts are unchanged: wrong method on a
    # known route is still 405, control-byte target still 404.
    resp = raw(b"DELETE /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n")
    assert status_of(resp) == 405, resp
    resp = raw(b"GET /api/ro\x01oms HTTP/1.1\r\nHost: x\r\n\r\n")
    assert status_of(resp) == 404, resp

    # HTTP/1.0 and HTTP/1.1 posts are legal and land.
    for line, marker in [
            (b"POST /api/post HTTP/1.0", "valid-http10-lands"),
            (b"POST /api/post HTTP/1.1", "valid-http11-lands")]:
        st, marker = post_line(line, marker)
        assert st == 200, (line, st)
        assert marker in messages()

    print("security07-request-line-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
