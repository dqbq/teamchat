"""Upgrade-Insecure-Requests refusal regression
(security-23).

Origin and Sec-Fetch-Site/Mode/Dest/User judge
where, how, as what and with what activation a
browser POST was driven, but none judges the
upgrade claim. The only value a browser ever
sends for the unforgeable
Upgrade-Insecure-Requests is "1", only on a
navigation, never a fetch(); so ANY field on
POST /api/post -- "1" included (Fetch Metadata
stripped from a form drive-by), plus "0", "?1",
"true", duplicate, empty or unknown -- must be
a truthful 403 before any handler, nothing
landing. No field (curl/CLI/agents, the PAGE
fetch) still posts, reads untouched (a browser
navigating to the page legitimately sends "1").
Forged-claim refusal only -- direct clients
send no field, so exact-name "you"
impersonation remains token-dependent and
unsolved here.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18223
DB = "/tmp/teamchat-security23-upgrade-insecure.db"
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


def post_head(head, marker, agent="security-23"):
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
    # "0" owner claim with no Origin and no other
    # Fetch Metadata first, as a forged drive-by
    # would present it.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"Upgrade-Insecure-Requests: 0\r\n",
        "uir-zero-owner-must-not-land", agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Upgrade-Insecure-Requests: ?1\r\n",
             "uir-structured-boolean-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Upgrade-Insecure-Requests: true\r\n",
             "uir-true-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Upgrade-Insecure-Requests:\r\n",
             "uir-empty-value-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Upgrade-Insecure-Requests: 1\r\n"
             b"Upgrade-Insecure-Requests: 1\r\n",
             "uir-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Upgrade-Insecure-Requests: banana\r\n",
             "uir-unknown-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"Upgrade-Insecure-Requests: 1\r\n",
             "uir-navigation-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"UPGRADE-INSECURE-REQUESTS: 1\r\n",
             "uir-navigation-case-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
             b"Upgrade-Insecure-Requests: 1\r\n",
             "uir-navigation-owner-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract: the legitimate
    # navigation "1" on a GET still serves; only
    # the drive-by POST is cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"Upgrade-Insecure-Requests: 1\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shape lands: no field only (curl/agents
    # and the PAGE fetch), owner name included.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-uir-lands", "security-23"),
            (b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n",
             "valid-owner-no-uir-lands", "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security23-upgrade-insecure-requests-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
