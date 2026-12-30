#!/usr/bin/env python3
"""Transfer-Encoding refusal regression (security-01).

This server implements only Content-Length framing. A request
carrying Transfer-Encoding (chunked or any value, plus the
near-miss spellings some proxies normalise) must be a truthful
400 before any handler, with nothing landing -- otherwise a
proxy honouring chunked and this server honouring
Content-Length disagree on where the request ends (smuggling).
Normal declared-length posts, a header merely mentioning the
name in its value, and a body whose text mentions it still
land. Framing integrity only -- no auth claim.
"""
import os
import socket
import subprocess
import urllib.parse
import urllib.request

PORT = 18193
DB = "/tmp/teamchat-security01-transfer-encoding.db"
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
        {"room": "lab", "agent": "security-01", "body": marker}).encode()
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

    # Chunked alongside a correct Content-Length: the classic
    # framing disagreement. 400, nothing lands.
    st, marker = post_raw(
        [b"Content-Length: {n}\r\n",
         b"Transfer-Encoding: chunked\r\n"],
        "te-plus-cl-must-not-land")
    assert st == 400, st
    assert marker not in messages()

    # Chunked alone, body actually chunk-framed: 400, no land.
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-01",
         "body": "chunked-only-must-not-land"}).encode()
    chunk = b"%x\r\n%s\r\n0\r\n\r\n" % (len(payload), payload)
    resp = raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
               b"Transfer-Encoding: chunked\r\n\r\n" + chunk)
    assert status_of(resp) == 400, resp
    assert "chunked-only-must-not-land" not in messages()

    # Near-miss spellings a proxy might normalise: 400 each.
    for line, marker in [
            (b"Transfer-Encoding : chunked\r\n",
             "te-space-colon-must-not-land"),
            (b"Transfer_Encoding: chunked\r\n",
             "te-underscore-must-not-land")]:
        st, marker = post_raw(
            [b"Content-Length: {n}\r\n", line], marker)
        assert st == 400, (line, st)
        assert marker not in messages()

    # Transfer-Encoding on a GET route is also refused, and a
    # normal GET still serves.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Transfer-Encoding: chunked\r\n\r\n")
    assert status_of(resp) == 400, resp
    assert urllib.request.urlopen(
        BASE + "/api/rooms", timeout=5).status == 200

    # Mentioning the name in another header's value is fine.
    st, marker = post_raw(
        [b"Content-Length: {n}\r\n",
         b"X-Note: Transfer-Encoding: chunked\r\n"],
        "te-mentioned-in-value-lands")
    assert st == 200, st
    assert marker in messages()

    # Body text mentioning it (urlencoded) is fine: only the
    # header block is scanned.
    data = urllib.parse.urlencode(
        {"room": "lab", "agent": "security-01",
         "body": "Transfer-Encoding: chunked is just text"}).encode()
    with urllib.request.urlopen(BASE + "/api/post", data, timeout=5) as r:
        assert r.status == 200 and r.read() == b"ok"
    assert "is just text" in messages()

    print("security01-transfer-encoding-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
