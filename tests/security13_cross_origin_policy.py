#!/usr/bin/env python3
"""Cross-Origin-Opener/Resource-Policy headers (security-13).

The ngrok-exposed PAGE is same-origin only, yet without
COOP a cross-origin page that opens it keeps a window
handle it can navigate or probe, and without CORP other
origins can embed our responses as subresources and read
timing/size signals off them. Every reply through the
single send path -- page, API, 404, and the 403 Origin
refusal -- must now carry exactly one
Cross-Origin-Opener-Policy: same-origin and exactly one
Cross-Origin-Resource-Policy: same-origin, with the
older guards (nosniff, frame-deny, no-referrer,
no-store, CSP, Permissions-Policy) unchanged. Defence
in depth only: it does not fix owner impersonation,
which still needs real auth.
"""
import os
import socket
import subprocess
import time
import urllib.request

PORT = 18213
DB = "/tmp/teamchat-security13-cross-origin-policy.db"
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
    for name in ("cross-origin-opener-policy:",
                 "cross-origin-resource-policy:"):
        lines = [ln for ln in head.split("\r\n")[1:]
                 if ln.lower().startswith(name)]
        assert len(lines) == 1, (name, lines, head)
        assert lines[0].split(":", 1)[1].strip() == "same-origin", lines
    # The older guards ride along unchanged.
    for guard in ("x-content-type-options: nosniff",
                  "x-frame-options: deny",
                  "referrer-policy: no-referrer",
                  "cache-control: no-store",
                  "content-security-policy: default-src 'self'",
                  "permissions-policy: accelerometer=()"):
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
    # POST: one COOP and one CORP each, statuses untouched.
    page = raw(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
    check(page, 200)
    check(raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n"), 200)
    check(raw(b"GET /no-such-route HTTP/1.1\r\nHost: x\r\n\r\n"), 404)
    check(raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
              b"Origin: http://evil.example\r\n"
              b"Content-Length: 0\r\n\r\n"), 403)

    print("security13-cross-origin-policy-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
