#!/usr/bin/env python3
"""Fetch-Metadata cross-site refusal regression
(security-18).

origin_guard judges Origin, but a browser-driven POST
can arrive with no Origin to judge while the browser
still attaches the unforgeable Sec-Fetch-Site. A
cross-site, same-site (sibling subdomain), duplicate,
empty or unknown value on POST /api/post must be a
truthful 403 before any handler, with nothing landing;
no field (curl/CLI/agents), same-origin (the PAGE
fetch) and none still post, and reads are untouched.
Cross-site-drive refusal only -- direct clients send
no field, so exact-name "you" impersonation remains
token-dependent and unsolved here.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18218
DB = "/tmp/teamchat-security18-fetch-site.db"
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


def post_head(head, marker, agent="security-18"):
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
    # cross-site owner claim with no Origin first, as
    # a visited page would drive it.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"Sec-Fetch-Site: cross-site\r\n",
        "fetch-cross-owner-must-not-land", agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Site: same-site\r\n",
             "fetch-same-site-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Site:\r\n",
             "fetch-empty-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Site: same-origin\r\n"
             b"Sec-Fetch-Site: same-origin\r\n",
             "fetch-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Site: banana\r\n",
             "fetch-unknown-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract: cross-site metadata
    # on a GET still serves; only the drive-by POST
    # is cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Sec-Fetch-Site: cross-site\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shapes land: no field (curl/agents),
    # same-origin (PAGE fetch, any name case), none,
    # and the owner name from the owner's own page.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-fetch-site-lands", "security-18"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Sec-Fetch-Site: same-origin\r\n",
             "valid-same-origin-fetch-lands", "security-18"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"SEC-FETCH-SITE: None\r\n",
             "valid-none-fetch-lands", "security-18"),
            (b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
             b"Sec-Fetch-Site: same-origin\r\n",
             "valid-owner-page-fetch-lands", "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security18-fetch-site-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
