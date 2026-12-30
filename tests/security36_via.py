"""Via refusal (security-36).

Via is the proxy-chain field: each
intermediary appends its protocol
and pseudonym, so one in a request
asserts named hops already handled
it. This origin has no such chain
for its fetch-only POST and no legal
client sends Via itself; one here
forges a hop claim or merges proxy
state into an origin request. Any
such field on POST /api/post is a
truthful 403, nothing lands; absent,
benign Authorization and benign
Connection still post, reads serve.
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

PORT = 18237
DB = "/tmp/teamchat-security36-via.db"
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


def post_head(head, marker, agent="security-36"):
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
        b"Via: 1.1 proxy.example\r\n",
        "via-hop-owner-must-not-land",
        agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Via: 1.0 a.example, 1.1 b.example\r\n",
             "via-chain-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Via: 1.1 forged\r\n",
             "via-pseudonym-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Via:\r\n",
             "via-empty-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Via: 1.1 a.example\r\n"
             b"Via: 1.1 b.example\r\n",
             "via-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Via: banana\r\n",
             "via-unknown-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"VIA: 1.1 proxy.example\r\n",
             "via-case-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract; only POST cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Via: 1.1 proxy.example\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shapes land: absent, Authorization, Connection.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-via-lands",
             "security-36"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Authorization: Basic abc\r\n",
             "valid-authorization-lands",
             "security-36"),
            (b"POST /api/post HTTP/1.1\r\n"
             b"Host: 127.0.0.1\r\n"
             b"Connection: close\r\n",
             "valid-owner-close-lands",
             "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security36-via-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
