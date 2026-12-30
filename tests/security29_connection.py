"""Connection hop-by-hop token refusal
regression (security-29).

Earlier guards judge the masquerade and
speculative claims a browser POST was
driven with, but none judges this strip
claim: Connection names the hop-by-hop
fields an intermediary must delete before
forwarding, so naming Authorization,
Cookie, an owner-token field, Host or a
framing field there asks a layer in front
of this server to strip exactly what this
handler judges by, while this server
ignores the list. So any Connection field
on POST /api/post naming anything but a
benign keep-alive/close/upgrade/te token
-- empty, repeated or unknown too -- must
be a truthful 403 before any handler,
nothing landing. Absent and benign tokens
(curl/CLI/agents, the PAGE fetch) still
post, reads untouched. Forged-claim
refusal only -- direct clients send a
benign token, so exact-name "you"
impersonation remains token-dependent and
unsolved here.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18229
DB = "/tmp/teamchat-security29-connection.db"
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


def post_head(head, marker, agent="security-29"):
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
    # Authorization strip claim on an owner post
    # first, as a forged drive-by would present it.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"Connection: Authorization\r\n",
        "connection-authorization-owner-must-not-land",
        agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: Cookie\r\n",
             "connection-cookie-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: X-Owner-Token\r\n",
             "connection-owner-token-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: Content-Length\r\n",
             "connection-framing-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: keep-alive, Authorization\r\n",
             "connection-mixed-list-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection:\r\n",
             "connection-empty-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: keep-alive, keep-alive\r\n",
             "connection-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: banana\r\n",
             "connection-unknown-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"CONNECTION: AUTHORIZATION\r\n",
             "connection-case-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract: the strip claim
    # on a GET still serves; only the POST is cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Connection: Authorization\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shapes land: absent and benign tokens
    # only (curl/agents and the PAGE fetch), owner
    # name included.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-connection-lands",
             "security-29"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Connection: keep-alive\r\n",
             "valid-keep-alive-lands",
             "security-29"),
            (b"POST /api/post HTTP/1.1\r\n"
             b"Host: 127.0.0.1\r\n"
             b"Connection: close\r\n",
             "valid-owner-close-lands",
             "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security29-connection-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
