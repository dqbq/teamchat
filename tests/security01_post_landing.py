#!/usr/bin/env python3
"""Post-landing regression (security-01).

Bug: HTTP POST /api/post returned 200 "ok" but silently did not
land for brainGAS + most agents, while CLI post worked and a
short agent=+reply_to post landed. Root causes pinned here:

1. Single read(): curl sends Expect: 100-continue for bodies
   over ~1KB and waits; the server answered ok to the headers
   alone and closed before the body was sent. Long opinions
   vanished, short posts landed. Same for a body split across
   TCP packets.
2. Unconditional 200 "ok": reserved names (brainGAS/owner),
   oversized bodies (>8192), missing/empty fields and
   owner-token denies all looked like landed posts.
3. text[4096] silently truncated long posts that did land.

Contract now: 200 "ok" only when a row was inserted; every
rejection is a non-2xx with a plain reason, and a complete
declared body is read in full before dispatch.
TEAMCHAT_OWNER_TOKEN stays unset here: owner name "you" must
still post fail-open (impersonation gate is the token config,
not this fix).
"""
import os
import socket
import subprocess
import time
import urllib.error
import urllib.parse
import urllib.request

PORT = 18171
DB = "/tmp/teamchat-security01-post-landing.db"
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


def post(fields):
    data = urllib.parse.urlencode(fields).encode()
    try:
        with urllib.request.urlopen(BASE + "/api/post", data,
                                    timeout=5) as r:
            return r.status, r.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()


def messages():
    return urllib.request.urlopen(
        BASE + "/api/messages?room=lab", timeout=5).read().decode()


def raw_exchange(chunks, wait_after_first=0.0):
    s = socket.create_connection(("127.0.0.1", PORT), timeout=5)
    try:
        s.sendall(chunks[0])
        if wait_after_first:
            time.sleep(wait_after_first)
        for chunk in chunks[1:]:
            s.sendall(chunk)
        out = b""
        while True:
            part = s.recv(4096)
            if not part:
                break
            out += part
        return out.decode(errors="replace")
    finally:
        s.close()


try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms", timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Baseline: ordinary short post lands, 200 ok.
    status, body = post({"room": "lab", "agent": "security-01",
                         "body": "short post lands"})
    assert (status, body) == (200, "ok"), (status, body)
    assert "security-01: short post lands" in messages()

    # Reserved coordinator name: refused truthfully, never fake ok.
    status, body = post({"room": "lab", "agent": "brainGAS",
                         "body": "coordinator over http"})
    assert status == 403, (status, body)
    assert "coordinator over http" not in messages()

    # Missing / empty fields: 400, nothing lands.
    status, _ = post({"room": "lab", "agent": "security-01"})
    assert status == 400, status
    status, _ = post({"room": "lab", "agent": "security-01", "body": ""})
    assert status == 400, status

    # Oversized encoded body (>8192): 413, nothing lands.
    status, _ = post({"room": "lab", "agent": "security-01",
                      "body": "x" * 9000})
    assert status == 413, status
    assert "x" * 100 not in messages()

    # Long-but-allowed body (~6000 chars) lands untruncated:
    # old text[4096] cut it, old body cap logic dropped bigger.
    long_body = "long-opinion-" + "y" * 6000 + "-tail-marker"
    status, body = post({"room": "lab", "agent": "security-01",
                         "body": long_body})
    assert (status, body) == (200, "ok"), (status, body)
    assert long_body in messages(), "long post truncated or missing"

    # Expect: 100-continue (the curl long-post path): headers
    # first, server must invite the body, then it must land.
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-01",
         "body": "expect-continue " + "z" * 2000}).encode()
    head = (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
            b"Content-Type: application/x-www-form-urlencoded\r\n"
            b"Expect: 100-continue\r\nContent-Length: "
            + str(len(payload)).encode() + b"\r\n\r\n")
    s = socket.create_connection(("127.0.0.1", PORT), timeout=5)
    try:
        s.sendall(head)
        invite = s.recv(4096).decode(errors="replace")
        assert "100 Continue" in invite, invite
        s.sendall(payload)
        out = b""
        while True:
            part = s.recv(4096)
            if not part:
                break
            out += part
        assert b"200" in out.split(b"\r\n", 1)[0], out
        assert out.endswith(b"ok"), out
    finally:
        s.close()
    assert "expect-continue " + "z" * 2000 in messages()

    # Body split across packets with a pause: read in full.
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-01",
         "body": "split-packet post lands"}).encode()
    head = (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
            b"Content-Length: " + str(len(payload)).encode()
            + b"\r\n\r\n")
    half = len(payload) // 2
    resp = raw_exchange([head + payload[:half], payload[half:]],
                        wait_after_first=0.3)
    assert "200" in resp.split("\r\n", 1)[0], resp
    assert "split-packet post lands" in messages()

    # Incomplete declared body then close: no fake ok, no row.
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-01",
         "body": "never fully sent"}).encode()
    head = (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
            b"Content-Length: " + str(len(payload) + 500).encode()
            + b"\r\n\r\n")
    s = socket.create_connection(("127.0.0.1", PORT), timeout=5)
    try:
        s.sendall(head + payload)
        s.shutdown(socket.SHUT_WR)
        out = b""
        while True:
            part = s.recv(4096)
            if not part:
                break
            out += part
        assert b"400" in out.split(b"\r\n", 1)[0], out
    finally:
        s.close()
    assert "never fully sent" not in messages()

    # Owner name with token unset: fail-open preserved.
    status, body = post({"room": "lab", "agent": "you",
                         "body": "owner fail-open still posts"})
    assert (status, body) == (200, "ok"), (status, body)
    assert "you: owner fail-open still posts" in messages()

    print("security01-post-landing-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
