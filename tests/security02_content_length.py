#!/usr/bin/env python3
"""Content-Length integrity regression (security-02).

Before: duplicate Content-Length took the last value, trailing
junk parsed as a prefix, and a malformed/missing length counted
as "complete", so POST /api/post parsed whatever body bytes
arrived in the first packet. Now (src/security/content_length
wired in teamserver.c): invalid length is a truthful 400 on any
route, a POST with no declared length is 400 incomplete, and
nothing lands in either case. Identical duplicates and the
normal PAGE/curl shape (one declared length, owner name "you"
fail-open while TEAMCHAT_OWNER_TOKEN is unset) still post.
Length integrity only -- no auth claim.
"""
import os
import socket
import subprocess
import urllib.error
import urllib.parse
import urllib.request

PORT = 18172
DB = "/tmp/teamchat-security02-content-length.db"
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


def post_raw(head_lines, marker):
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-02", "body": marker}).encode()
    head = b"POST /api/post HTTP/1.1\r\nHost: x\r\n" + b"".join(
        line.replace(b"{n}", str(len(payload)).encode())
        for line in head_lines) + b"\r\n"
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

    # Differing duplicates: ambiguous, 400, nothing lands.
    st, marker = post_raw(
        [b"Content-Length: {n}\r\n", b"Content-Length: 1\r\n"],
        "dup-differing-must-not-land")
    assert st == 400, st
    assert marker not in messages()

    # Trailing junk after digits: 400, nothing lands.
    st, marker = post_raw([b"Content-Length: {n}junk\r\n"],
                          "trailing-junk-must-not-land")
    assert st == 400, st
    assert marker not in messages()

    # Negative length: 400, nothing lands.
    st, marker = post_raw([b"Content-Length: -1\r\n"],
                          "negative-must-not-land")
    assert st == 400, st
    assert marker not in messages()

    # No declared length at all (body in the same packet):
    # 400 incomplete, never parse-the-first-packet.
    st, marker = post_raw([], "missing-length-must-not-land")
    assert st == 400, st
    assert marker not in messages()

    # Identical duplicates are unambiguous: lands.
    st, marker = post_raw(
        [b"Content-Length: {n}\r\n", b"content-length: {n}\r\n"],
        "identical-duplicate-lands")
    assert st == 200, st
    assert marker in messages()

    # Padding / leading zeros: lands.
    st, marker = post_raw([b"Content-Length:\t 000{n} \r\n"],
                          "padded-length-lands")
    assert st == 200, st
    assert marker in messages()

    # Invalid length on a GET route is also a truthful 400,
    # and a normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Content-Length: 5x\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Owner posting flow untouched: "you" with token unset
    # still posts fail-open through the normal declared-length
    # shape the PAGE sends.
    data = urllib.parse.urlencode(
        {"room": "lab", "agent": "you",
         "body": "owner flow still posts"}).encode()
    with urllib.request.urlopen(BASE + "/api/post", data, timeout=5) as r:
        assert r.status == 200 and r.read() == b"ok"
    assert "you: owner flow still posts" in messages()

    # Reserved name still truthful 403, not weakened.
    data = urllib.parse.urlencode(
        {"room": "lab", "agent": "brainGAS",
         "body": "reserved still refused"}).encode()
    try:
        urllib.request.urlopen(BASE + "/api/post", data, timeout=5)
        raise AssertionError("reserved name posted")
    except urllib.error.HTTPError as e:
        assert e.code == 403, e.code
    assert "reserved still refused" not in messages()

    print("security02-content-length-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
