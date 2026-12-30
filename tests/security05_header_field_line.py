#!/usr/bin/env python3
"""Invalid field-line refusal regression (security-05).

A non-empty header line with no colon, or with the colon at
the line start (empty field name), is not a field line: this
server's scans silently skip it while a proxy may reject it
or read it as a new request. It must be a truthful 400 before
any handler, with nothing landing. Normal posts, normal GETs,
an empty header value and a colon inside a value still work.
Header-shape integrity only -- no auth claim, owner
impersonation remains unsolved.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18197
DB = "/tmp/teamchat-security05-header-field-line.db"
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
        {"room": "lab", "agent": "security-05", "body": marker}).encode()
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

    # Invalid field lines: 400 each, nothing lands. The junk
    # second-request-line shape is the smuggling-flavoured one:
    # a parser that reads it as a new request disagrees with
    # this server about where the request ends.
    for line, marker in [
            (b"junkline\r\n", "junk-line-must-not-land"),
            (b"GET /api/rooms HTTP/1.1\r\n",
             "second-request-line-must-not-land"),
            (b": x\r\n", "empty-name-must-not-land")]:
        st, marker = post_raw(line, marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # An invalid field line on a GET route is also refused, and
    # a normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\njunk\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Empty value and colon inside the value are legal and land.
    st, marker = post_raw(b"X-A:\r\nX-B: b : c\r\n",
                          "valid-field-lines-land")
    assert st == 200, st
    assert marker in messages()

    print("security05-header-field-line-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
