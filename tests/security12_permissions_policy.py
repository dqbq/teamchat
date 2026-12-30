#!/usr/bin/env python3
"""Permissions-Policy response header (security-12).

The PAGE uses no powerful-feature API at all, yet without
a Permissions-Policy any injected or embedded content in
the ngrok-exposed page could prompt for camera,
microphone, geolocation or payment in the owner's
browser. Every reply through the single send path --
page, API, 404, and the 403 Origin refusal -- must now
carry exactly one deny-all Permissions-Policy (empty
allowlist per feature), with the older guards (nosniff,
frame-deny, no-referrer, no-store, CSP) unchanged.
Defence in depth only: it does not fix owner
impersonation, which still needs real auth.
"""
import os
import socket
import subprocess
import time
import urllib.request

PORT = 18212
DB = "/tmp/teamchat-security12-permissions-policy.db"
BASE = f"http://127.0.0.1:{PORT}"
POLICY = ("accelerometer=(), autoplay=(), camera=(), "
          "display-capture=(), encrypted-media=(), "
          "fullscreen=(), geolocation=(), gyroscope=(), "
          "magnetometer=(), microphone=(), midi=(), "
          "payment=(), picture-in-picture=(), "
          "publickey-credentials-get=(), "
          "screen-wake-lock=(), usb=(), "
          "xr-spatial-tracking=()")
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


def check(resp, want_status):
    head = resp.split("\r\n\r\n", 1)[0]
    status = int(head.split(" ", 2)[1])
    assert status == want_status, (status, head)
    lines = [ln for ln in head.split("\r\n")[1:]
             if ln.lower().startswith("permissions-policy:")]
    assert len(lines) == 1, (lines, head)
    assert lines[0].split(":", 1)[1].strip() == POLICY, lines
    # No feature is granted to anyone, not even self.
    assert "(self" not in lines[0] and "*" not in lines[0], lines
    # The older guards ride along unchanged.
    for guard in ("x-content-type-options: nosniff",
                  "x-frame-options: deny",
                  "referrer-policy: no-referrer",
                  "cache-control: no-store",
                  "content-security-policy: default-src 'self'"):
        assert guard in head.lower(), (guard, head)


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

    # Page, API read, unknown route, refused cross-site
    # POST: one deny-all policy each, statuses untouched.
    page = raw(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
    check(page, 200)
    check(raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n"), 200)
    check(raw(b"GET /no-such-route HTTP/1.1\r\nHost: x\r\n\r\n"), 404)
    check(raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
              b"Origin: http://evil.example\r\n"
              b"Content-Length: 0\r\n\r\n"), 403)

    print("security12-permissions-policy-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
