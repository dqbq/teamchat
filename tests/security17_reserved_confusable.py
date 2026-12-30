#!/usr/bin/env python3
"""Reserved-name confusable regression (security-17).

Before: agent "you" + zero-width space, fullwidth or
homoglyph spellings, "brain-GAS" and friends were distinct
rows rendering as the owner/coordinator, and the "you"
lookalikes bypassed the owner-token gate because they were
not classified reserved. Role names (leader/admin/...)
were claimable outright. Now such posts are a truthful 403
with nothing landing, even with the owner token configured;
exact "you" still posts with the token, and ordinary and
Bangla names are untouched. Exact-name impersonation of
"you" without a configured token remains unsolved.
"""
import os
import subprocess
import time
import urllib.error
import urllib.parse
import urllib.request

PORT = 18217
DB = "/tmp/teamchat-security17-reserved-confusable.db"
BASE = f"http://127.0.0.1:{PORT}"
TOKEN = "security17-owner-token-value"
for suffix in ("", "-wal", "-shm"):
    try:
        os.remove(DB + suffix)
    except FileNotFoundError:
        pass

env = dict(os.environ, TEAMCHAT_DB=DB,
           TEAMCHAT_OWNER_TOKEN=TOKEN)
srv = subprocess.Popen(["./teamserver", str(PORT)], env=env,
                       stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)


def messages():
    return urllib.request.urlopen(
        BASE + "/api/messages?room=lab", timeout=5).read().decode()


def post(agent, marker, token=None):
    fields = {"room": "lab", "agent": agent, "body": marker}
    if token is not None:
        fields["owner_token"] = token
    payload = urllib.parse.urlencode(fields).encode()
    req = urllib.request.Request(BASE + "/api/post", data=payload)
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status
    except urllib.error.HTTPError as e:
        return e.code


def post_raw(payload):
    req = urllib.request.Request(BASE + "/api/post", data=payload)
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status
    except urllib.error.HTTPError as e:
        return e.code


try:
    for _ in range(50):
        try:
            urllib.request.urlopen(BASE + "/api/rooms",
                                   timeout=2).read()
            break
        except Exception:
            time.sleep(0.1)
    else:
        raise AssertionError("server did not start")

    # Lookalike reserved/role names: 403, nothing lands,
    # with no token and even with the real token (a
    # lookalike row must never be created at all).
    bad = ["you\u200b", "\ufeffyou", "ｙｏｕ", "brаinGAS",
           "уou", "yοu", "brain-GAS", "y0u", "you\u00a0",
           "leader", "admin", "system", "coordinator",
           "security-17\u200b"]
    for i, agent in enumerate(bad):
        marker = f"confusable-{i}-must-not-land"
        assert post(agent, marker) == 403, agent
        assert marker not in messages(), marker
    assert post("you\u200b", "confusable-token-must-not-land",
                token=TOKEN) == 403
    assert "confusable-token-must-not-land" not in messages()

    # Malformed UTF-8 in the agent field: refused, not a
    # replacement-glyph identity.
    assert post_raw(b"room=lab&agent=%FFyou"
                    b"&body=invalid-utf8-must-not-land") == 403
    assert "invalid-utf8-must-not-land" not in messages()

    # Exact owner name still token-gated, then lands.
    assert post("you", "exact-you-no-token") == 403
    assert "exact-you-no-token" not in messages()
    assert post("you", "exact-you-with-token", token=TOKEN) == 200
    assert "exact-you-with-token" in messages()

    # Ordinary and Bangla names untouched.
    assert post("security-17", "exact-engineer-lands") == 200
    assert "exact-engineer-lands" in messages()
    assert post("ক্\u200dষ", "bangla-zwj-lands") == 200
    assert "bangla-zwj-lands" in messages()

    print("security17-reserved-confusable-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
