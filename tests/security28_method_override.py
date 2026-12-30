"""X-HTTP-Method-Override refusal
regression (security-28).

Origin and the Fetch-Metadata / purpose
guards judge where, how, as what and with
what speculative claim a browser POST was
driven, but none judges this masquerade
claim: X-HTTP-Method-Override exists so a
POST can pose as PUT/DELETE/... to a
framework or intermediary that honours it,
while this server routes on the request
line alone; so ANY field on POST /api/post
-- "PUT"/"DELETE"/"GET" included, plus
empty, duplicate or unknown -- must be a
truthful 403 before any handler, nothing
landing. No field (curl/CLI/agents, the
PAGE fetch) still posts, reads untouched.
Forged-claim refusal only -- direct
clients send no field, so exact-name
"you" impersonation remains
token-dependent and unsolved here.
"""
import os
import socket
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18228
DB = "/tmp/teamchat-security28-method-override.db"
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


def post_head(head, marker, agent="security-28"):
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
    # "DELETE" owner claim with no Origin and no
    # other Fetch Metadata first, as a forged
    # drive-by would present it.
    st, marker = post_head(
        b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
        b"X-HTTP-Method-Override: DELETE\r\n",
        "method-override-delete-owner-must-not-land",
        agent="you")
    assert st == 403, st
    assert marker not in messages()
    for head, marker in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-HTTP-Method-Override: PUT\r\n",
             "method-override-put-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-HTTP-Method-Override: GET\r\n",
             "method-override-get-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-HTTP-Method-Override:\r\n",
             "method-override-empty-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-HTTP-Method-Override: PUT\r\n"
             b"X-HTTP-Method-Override: PUT\r\n",
             "method-override-duplicate-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-HTTP-Method-Override: banana\r\n",
             "method-override-unknown-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
             b"X-HTTP-METHOD-OVERRIDE: PUT\r\n",
             "method-override-case-must-not-land"),
            (b"POST /api/post HTTP/1.1\r\nHost: 127.0.0.1\r\n"
             b"X-HTTP-Method-Override: PUT\r\n",
             "method-override-owner-must-not-land")]:
        st, marker = post_head(head, marker)
        assert st == 403, (head, st)
        assert marker not in messages()

    # Reads keep their contract: the override
    # claim on a GET still serves; only the
    # masquerading POST is cut.
    resp = raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
               b"X-HTTP-Method-Override: PUT\r\n\r\n")
    assert status_of(resp) == 200, resp

    # Legal shape lands: no field only
    # (curl/agents and the PAGE fetch), owner
    # name included.
    for head, marker, agent in [
            (b"POST /api/post HTTP/1.1\r\nHost: x\r\n",
             "valid-no-method-override-lands",
             "security-28"),
            (b"POST /api/post HTTP/1.1\r\n"
             b"Host: 127.0.0.1\r\n",
             "valid-owner-no-method-override-lands",
             "you")]:
        st, marker = post_head(head, marker, agent=agent)
        assert st == 200, (head, st)
        assert marker in messages()

    print("security28-method-override-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
