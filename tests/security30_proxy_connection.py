"""Proxy-Connection refusal (security-30).

security-29 judges Connection and leaves
its legacy proxy-addressed twin unjudged;
a layer in front may honour it and strip
fields this handler judges by. Any
Proxy-Connection on POST /api/post is a
truthful 403, nothing lands; absent and
benign Connection still post, reads serve.
Forged-claim refusal only; exact-name
"you" impersonation remains
token-dependent and unsolved here.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18230
DB = "/tmp/teamchat-security30-proxy-connection.db"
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


def post_head(head, marker, agent="security-30"):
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

    # Bad shapes: 403 each, nothing lands.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"Proxy-Connection: Authorization\r\n",
        "proxy-connection-authorization-owner-must-not-land",
        agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection: Cookie\r\n",
             "proxy-connection-cookie-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection: X-Owner-Token\r\n",
             "proxy-connection-owner-token-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection: Content-Length\r\n",
             "proxy-connection-framing-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection: keep-alive, Authorization\r\n",
             "proxy-connection-mixed-list-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection:\r\n",
             "proxy-connection-empty-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection: keep-alive, keep-alive\r\n",
             "proxy-connection-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Proxy-Connection: banana\r\n",
             "proxy-connection-unknown-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"PROXY-CONNECTION: AUTHORIZATION\r\n",
             "proxy-connection-case-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract; only POST cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Proxy-Connection: Authorization\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shapes land: absent, benign Connection.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-proxy-connection-lands",
             "security-30"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: keep-alive\r\n",
             "valid-keep-alive-lands",
             "security-30"),
            (b"POST /api/post HTTP/1.1\r\n"
             b"Host: 127.0.0.1\r\n"
             b"Connection: close\r\n",
             "valid-owner-close-lands",
             "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security30-proxy-proxy-connection-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
