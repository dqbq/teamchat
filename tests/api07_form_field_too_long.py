#!/usr/bin/env python3
"""Form-field too-long regression (api-07).

Before: tc_api_form_field truncated an over-long value to a
terminated prefix and returned 1, so POST /api/post with a
128-byte agent= (or room=) landed under its 127-byte prefix --
an identity/room the poster never named -- an over-long
owner_token= was compared as its truncated prefix, and an
over-long reply_to= was prefix-parsed. Query params already
refused this shape (-1, never a prefix); form fields did not.

Now: decoded length decides. Over-long room/agent/body is a
truthful 400 "field too long" with nothing landed; a
%-encoded value that decodes to fit lands whole; over-long
reply_to neutralises to 0; over-long owner_token fails closed
(a valid configured token caps at 128 bytes, so the old
159-byte truncated prefix could never have matched one).
"""
import os
import subprocess
import time
import urllib.error
import urllib.parse
import urllib.request

PORT = 18207
DB = "/tmp/teamchat-api07-form-too-long.db"
BASE = f"http://127.0.0.1:{PORT}"
for suffix in ("", "-wal", "-shm"):
    try:
        os.remove(DB + suffix)
    except FileNotFoundError:
        pass


def start(owner_token=None):
    env = dict(os.environ, TEAMCHAT_DB=DB)
    env.pop("TEAMCHAT_OWNER_TOKEN", None)
    if owner_token is not None:
        env["TEAMCHAT_OWNER_TOKEN"] = owner_token
    srv = subprocess.Popen(["./teamserver", str(PORT)], env=env,
                           stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL)
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms", timeout=2).read()
            return srv
        except Exception:
            time.sleep(0.1)
    srv.terminate()
    raise AssertionError("server did not start")


def get(path):
    return urllib.request.urlopen(BASE + path, timeout=5).read().decode()


def post_raw(payload):
    req = urllib.request.Request(BASE + "/api/post", data=payload)
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, resp.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()


def post(fields):
    return post_raw(urllib.parse.urlencode(fields).encode())


srv = start()
try:
    # Exact fit: a 127-byte agent name lands whole.
    agent127 = "a" * 127
    st, _ = post({"room": "lab", "agent": agent127,
                  "body": "exact-fit-lands"})
    assert st == 200, st
    assert "exact-fit-lands" in get("/api/messages?room=lab")

    # One byte over: 400 field too long, nothing lands, and the
    # 127-byte prefix identity is never created.
    st, resp = post({"room": "lab", "agent": "b" * 128,
                     "body": "overlong-agent-must-not-land"})
    assert st == 400 and "field too long" in resp, (st, resp)
    assert "overlong-agent-must-not-land" not in get("/api/messages?room=lab")
    assert "b" * 127 not in get("/api/agents")

    # Over-long room likewise: no prefix room is created.
    st, resp = post({"room": "r" * 128, "agent": "api-07",
                     "body": "overlong-room-must-not-land"})
    assert st == 400 and "field too long" in resp, (st, resp)
    assert "r" * 127 not in get("/api/rooms")

    # Decoded length decides: %61 x127 is 381 raw bytes but
    # decodes to the same 127-byte name, so it lands whole.
    st, _ = post_raw(b"room=lab&agent=" + b"%61" * 127 +
                     b"&body=encoded-fit-lands")
    assert st == 200, st
    msgs = get("/api/messages?room=lab")
    assert f"{agent127}: encoded-fit-lands" in msgs, msgs[-400:]

    # Over-long reply_to neutralises to no parent instead of
    # prefix-parsing its first 31 digits as a parent id.
    st, _ = post({"room": "lab", "agent": "api-07",
                  "body": "parent-marker"})
    assert st == 200, st
    st, _ = post_raw(b"room=lab&agent=api-07&body=overlong-reply-lands"
                     b"&reply_to=" + b"1" * 40)
    assert st == 200, st
    line = [ln for ln in get("/api/messages?room=lab").splitlines()
            if "overlong-reply-lands" in ln]
    assert len(line) == 1 and " >" not in line[0], line

    # Missing stays missing, distinct from too long.
    st, resp = post({"room": "lab", "agent": "api-07"})
    assert st == 400 and "missing" in resp, (st, resp)
finally:
    srv.terminate()
    srv.wait()

# Owner token: an over-long presentation (decoded >= the
# 160-byte presented buffer) must fail closed and the exact
# token still posts as the owner name. A valid configured
# token caps at 128 bytes (owner_token.h), so a truncated
# 159-byte prefix could never have matched one anyway; this
# pins the verdict, not a prefix-match exploit.
token = "t" * 64
srv = start(owner_token=token)
try:
    st, _ = post({"room": "lab", "agent": "you",
                  "body": "overlong-token-must-not-land",
                  "owner_token": token + "x" * 100})
    assert st == 403, st
    assert "overlong-token-must-not-land" not in get("/api/messages?room=lab")
    st, _ = post({"room": "lab", "agent": "you",
                  "body": "exact-token-lands",
                  "owner_token": token})
    assert st == 200, st
    assert "exact-token-lands" in get("/api/messages?room=lab")
    print("api07-form-field-too-long-ok")
finally:
    srv.terminate()
    srv.wait()
