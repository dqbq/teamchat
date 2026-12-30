#!/usr/bin/env python3
"""Body-framing refusal regression (security-16).

Bytes received past the declared Content-Length stayed in
the request buffer and the POST handler parsed form fields
from the whole remainder: Content-Length: 0 (or a short
length) plus extra room/agent/body bytes in the same
packet landed a post the declared framing never contained,
while a proxy honouring the length saw an empty/short
body and a second request. A GET with undeclared trailing
bytes served the same smuggled shape. Such requests must
now be a truthful 400 before any handler, with nothing
landing; exact-length posts and plain reads are unchanged.
Framing integrity only -- owner impersonation remains
unsolved and still needs the owner token configured.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18216
DB = "/tmp/teamchat-security16-body-framing.db"
BASE = f"http://127.0.0.1:{PORT}"
for suffix in ("", "-wal", "-shm"):
    try:
        os.remove(DB + suffix)
    except FileNotFoundError:
        pass

env = dict(os.environ, TEAMCHAT_DB=DB)
env.pop("TEAMCHAT_OWNER_TOKEN", None)
srv = subprocess.Popen(["./teamserver", str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)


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


def payload(marker, agent="security-16"):
    return urllib.parse.urlencode(
        {"room": "lab", "agent": agent, "body": marker}).encode()


try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms",
                                   timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Zero declared length, whole form body past it: the
    # owner-name shape first, as a smuggled post would aim.
    body = payload("zero-length-owner-must-not-land", agent="you")
    resp = raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
               b"Content-Type: application/x-www-form-urlencoded\r\n"
               b"Content-Length: 0\r\n\r\n" + body)
    assert status_of(resp) == 400, resp
    assert "zero-length-owner-must-not-land" not in messages()

    # Short declared length, fields past it must not land.
    body = payload("short-length-must-not-land")
    resp = raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
               b"Content-Length: 4\r\n\r\nx=1&" + body)
    assert status_of(resp) == 400, resp
    assert "short-length-must-not-land" not in messages()

    # One trailing byte past an otherwise exact body.
    body = payload("trailing-byte-must-not-land")
    resp = raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
               b"Content-Length: " + str(len(body)).encode()
               + b"\r\n\r\n" + body + b"X")
    assert status_of(resp) == 400, resp
    assert "trailing-byte-must-not-land" not in messages()

    # Undeclared trailing bytes on a read: a second
    # request shape is refused, not served as inert.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n"
               b"GET /api/post HTTP/1.1\r\nHost: x\r\n\r\n")
    assert status_of(resp) == 400, resp

    # Legal shapes unchanged: exact-length post lands,
    # header-only read serves, exact-length GET body is
    # still read-and-ignored as before.
    body = payload("exact-length-lands")
    resp = raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
               b"Content-Length: " + str(len(body)).encode()
               + b"\r\n\r\n" + body)
    assert status_of(resp) == 200, resp
    assert "exact-length-lands" in messages()
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n")
    assert status_of(resp) == 200, resp
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Content-Length: 3\r\n\r\nabc")
    assert status_of(resp) == 200, resp

    print("security16-body-framing-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
