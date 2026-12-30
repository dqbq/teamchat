#!/usr/bin/env python3
"""Fetch-Metadata destination refusal regression
(security-20).

Origin, Sec-Fetch-Site and Sec-Fetch-Mode judge
where/how a browser POST was driven, but an
intermediary can strip them while Sec-Fetch-Dest
still says what the browser thinks it is loading:
a form POST is document, an embed iframe, a
subresource image/script. Those, plus duplicate,
empty or unknown values on POST /api/post, must
be a truthful 403 before any handler, nothing
landing; no field (curl/CLI/agents) and empty
(the PAGE fetch) still post, reads untouched.
Cross-site-drive refusal only -- direct clients
send no field, so exact-name "you" impersonation
remains token-dependent and unsolved here.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18220
DB = "/tmp/teamchat-security20-fetch-dest.db"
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


def post_head(head, marker, agent="security-20"):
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

    # Bad shapes: 403 each, nothing lands -- the
    # document form owner claim with no Origin, no
    # Sec-Fetch-Site and no Sec-Fetch-Mode first,
    # as a visited page would drive it.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"Sec-Fetch-Dest: document\r\n",
        "dest-document-owner-must-not-land", agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Dest: iframe\r\n",
             "dest-iframe-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Dest: image\r\n",
             "dest-image-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Dest:\r\n",
             "dest-empty-value-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Dest: empty\r\n"
             b"Sec-Fetch-Dest: empty\r\n",
             "dest-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Dest: banana\r\n",
             "dest-unknown-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract: document metadata
    # on a GET still serves; only the drive-by POST
    # is cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Sec-Fetch-Dest: document\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shapes land: no field (curl/agents),
    # empty (PAGE fetch, any name/value case), and
    # the owner name from the owner's own page.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-fetch-dest-lands", "security-20"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Dest: empty\r\n",
             "valid-empty-fetch-lands", "security-20"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"SEC-FETCH-DEST: EMPTY\r\n",
             "valid-empty-case-lands", "security-20"),
            (b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
             b"Sec-Fetch-Dest: empty\r\n",
             "valid-owner-page-dest-lands", "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security20-fetch-dest-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
