#!/usr/bin/env python3
"""Unknown/duplicate/empty Expect refusal regression (security-09).

The only expectation this server understands is 100-continue.
Nothing judged the field: the continue check substring-scanned
the whole header block (the token inside any other value
triggered a 100 Continue nobody asked for) and an unknown
Expect was silently ignored while the POST landed, though
RFC 9110 requires 417. It must be a truthful 417 before any
handler, with nothing landing; exactly one legal
Expect: 100-continue still gets its interim response and
lands, and the token in another field's value stays inert.
Header-shape integrity only -- no auth claim, owner
impersonation remains unsolved.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18209
DB = "/tmp/teamchat-security09-expect-header.db"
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
        {"room": "lab", "agent": "security-09", "body": marker}).encode()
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

    # Bad Expect shapes: 417 each, nothing lands.
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Expect: banana\r\n",
             "unknown-expect-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Expect:\r\n",
             "empty-expect-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Expect: 100-continue\r\nExpect: 100-continue\r\n",
             "duplicate-expect-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Expect: 100-continue, banana\r\n",
             "list-expect-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Expect: 100-continue;x=1\r\n",
             "parameterised-expect-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 417, (head, st)
        assert marker not in messages()

    # An unknown Expect on a GET route is also refused, and a
    # normal GET (urllib sends no Expect) still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Expect: banana\r\n\r\n")
    assert status_of(resp) == 417, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Legal shapes land: exactly one 100-continue (any name
    # case), no Expect at all, and the token inside another
    # field's value (inert, no interim response owed).
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Expect: 100-continue\r\n",
             "valid-expect-continue-lands"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"EXPECT: 100-Continue\r\n",
             "valid-uppercase-expect-lands"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-expect-lands"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-Note: 100-continue\r\n",
             "token-in-other-value-lands")]:
        st, marker = post_head(head, marker)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security09-expect-header-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
