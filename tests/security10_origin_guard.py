#!/usr/bin/env python3
"""Cross-site Origin refusal regression (security-10).

POST /api/post is a CORS-simple shape, so any page the
owner visits could form-POST as "you" (or any engineer)
from the owner's browser, and nothing judged the Origin
browsers always attach to such a POST. A cross-site,
"null", duplicate, empty or malformed Origin must be a
truthful 403 before any handler, with nothing landing;
no Origin (curl/CLI/agents) and a same-authority Origin
(the PAGE fetch) still post, and reads are untouched.
Cross-site-drive refusal only -- direct clients can
still claim unreserved names, owner impersonation
remains unsolved, the owner token stays the "you" gate.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18210
DB = "/tmp/teamchat-security10-origin-guard.db"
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


def post_head(head, marker, agent="security-10"):
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": agent, "body": marker}).encode()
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

    # Bad Origin shapes: 403 each, nothing lands -- the
    # cross-site owner claim first, as a visited page
    # would drive it.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"Origin: http://evil.example\r\n",
        "cross-site-owner-must-not-land", agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Origin: http://evil.example\r\n",
             "cross-site-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Origin: null\r\n",
             "null-origin-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Origin:\r\n",
             "empty-origin-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Origin: http://x\r\nOrigin: http://x\r\n",
             "duplicate-origin-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Origin: http://x@evil.example\r\n",
             "userinfo-origin-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x:8080\r\n"
             b"Origin: http://x:9090\r\n",
             "wrong-port-origin-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract: a cross-site Origin on a
    # GET still serves (CORS already withholds the body
    # from the other site; only the drive-by POST is cut).
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Origin: http://evil.example\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shapes land: no Origin at all (curl/agents),
    # same-authority Origin (PAGE fetch, any name case),
    # and the owner name from the owner's own page.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-origin-lands", "security-10"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Origin: http://x\r\n",
             "valid-same-origin-lands", "security-10"),
            (b"POST /api/post HTTP/1.1\r\nHost: X\r\n"
             b"ORIGIN: https://x:443\r\n",
             "valid-case-origin-lands", "security-10"),
            (b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
             b"Origin: http://127.0.0.1\r\n",
             "valid-owner-page-lands", "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security10-origin-guard-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
