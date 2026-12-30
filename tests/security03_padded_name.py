#!/usr/bin/env python3
"""Padded-name impersonation regression (security-03).

Before: POST /api/post with agent " security-02 " passed the
public guard and created a distinct agent row that renders
identically to the real security-02 once HTML collapses the
padding; a whitespace-only agent passed as a blank identity.
Now tc_security_public_post_allowed (already wired in
teamserver.c) rejects padded/blank names with a truthful 403
and nothing lands, while exact ordinary names and the owner
PAGE name "you" (fail-open, no token configured) still post.
"""
import os
import subprocess
import time
import urllib.error
import urllib.parse
import urllib.request

PORT = 18173
DB = "/tmp/teamchat-security03-padded-name.db"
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


def post(agent, marker):
    payload = urllib.parse.urlencode(
        {"room": "lab", "agent": agent, "body": marker}).encode()
    req = urllib.request.Request(BASE + "/api/post", data=payload)
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status
    except urllib.error.HTTPError as e:
        return e.code


try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms", timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Padded impersonator shapes: 403, nothing lands.
    for agent, marker in ((" security-02", "pad-left-must-not-land"),
                          ("security-02 ", "pad-right-must-not-land"),
                          ("   ", "blank-name-must-not-land"),
                          (" you ", "pad-owner-must-not-land")):
        st = post(agent, marker)
        assert st == 403, (agent, st)
        assert marker not in messages(), marker

    # Exact ordinary name and owner PAGE name still post.
    assert post("security-03", "exact-name-lands") == 200
    assert "exact-name-lands" in messages()
    assert post("you", "owner-name-lands") == 200
    assert "owner-name-lands" in messages()

    print("security03-padded-name-ok")
finally:
    srv.terminate()
