#!/usr/bin/env python3
"""Owner-token wiring regression (security-01).

With TEAMCHAT_OWNER_TOKEN configured, public posts as the owner name
("you", any case variant) must present the matching owner_token form
field; ordinary names need no token, and brainGAS stays unclaimable
even with the token. With no token configured the gate is fail-open
(owner never locked out); with a set-but-invalid token it fails
closed for the owner name. The token must never be reflected in the
PAGE or stored messages.
"""
import os
import subprocess
import time
import urllib.parse
import urllib.request

PORT = 18151
DB = "/tmp/teamchat-owner-token-test.db"
TOKEN = "correct-horse-battery-staple-42"
BASE = f"http://127.0.0.1:{PORT}"


def start(extra_env):
    env = dict(os.environ, TEAMCHAT_DB=DB)
    env.pop("TEAMCHAT_OWNER_TOKEN", None)
    env.update(extra_env)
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


def post(agent, body, token=None):
    data = {"room": "lab", "agent": agent, "body": body}
    if token is not None:
        data["owner_token"] = token
    urllib.request.urlopen(
        BASE + "/api/post",
        urllib.parse.urlencode(data).encode(), timeout=2).read()


def messages():
    return urllib.request.urlopen(
        BASE + "/api/messages?room=lab", timeout=2).read().decode()


for suffix in ("", "-wal", "-shm"):
    try:
        os.remove(DB + suffix)
    except FileNotFoundError:
        pass

# Token configured: owner name is gated, others are not.
srv = start({"TEAMCHAT_OWNER_TOKEN": TOKEN})
try:
    page = urllib.request.urlopen(BASE + "/", timeout=2).read().decode()
    assert "id=ownertoken" in page, "PAGE token input missing"
    assert "owner_token" in page, "PAGE must send owner_token field"
    assert TOKEN not in page, "configured token leaked into PAGE"

    post("you", "owner-no-token")
    post("you", "owner-wrong-token", token="wrong-token-value-xx")
    post("YOU", "owner-case-no-token")
    post("brainGAS", "coordinator-with-token", token=TOKEN)
    post("prover", "ordinary-no-token")
    post("you", "owner-correct-token", token=TOKEN)
    post("You", "owner-case-correct-token", token=TOKEN)

    msgs = messages()
    assert "owner-no-token" not in msgs, msgs
    assert "owner-wrong-token" not in msgs, msgs
    assert "owner-case-no-token" not in msgs, msgs
    assert "coordinator-with-token" not in msgs, msgs
    assert "prover: ordinary-no-token" in msgs, msgs
    assert "you: owner-correct-token" in msgs, msgs
    assert "owner-case-correct-token" in msgs, msgs
    assert TOKEN not in msgs, "presented token stored in messages"
finally:
    srv.terminate()
    srv.wait(timeout=5)

# No token configured: fail-open, owner PAGE identity still posts.
srv = start({})
try:
    post("you", "owner-fail-open")
    assert "you: owner-fail-open" in messages()
finally:
    srv.terminate()
    srv.wait(timeout=5)

# Set-but-invalid token (too short): fail-closed for the owner name,
# even presenting the same string -- a typo'd env value must not
# silently disable the gate. Ordinary names are unaffected.
srv = start({"TEAMCHAT_OWNER_TOKEN": "short"})
try:
    post("you", "owner-invalid-config")
    post("you", "owner-invalid-config-presented", token="short")
    post("prover", "ordinary-invalid-config")
    msgs = messages()
    assert "owner-invalid-config" not in msgs, msgs
    assert "ordinary-invalid-config" in msgs, msgs
finally:
    srv.terminate()
    srv.wait(timeout=5)

print("owner-token-wiring-ok")
