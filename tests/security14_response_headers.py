#!/usr/bin/env python3
"""Response-header send-path audit (security-14).

security-11/12/13 grew the security header block, but
only sampled page/API/404/403 replies. This guard pins
the invariant behind them: send_resp_status_extra in
teamserver.c is the ONLY final-response send path and
the only place the security headers are appended, so
every final status -- success, routing errors and the
early guard rejects (400/403/415/417) alike -- carries
exactly one of each. The single write outside that path
is the interim 100 Continue in read_request: it carries
no content, so content headers on a 1xx would be
ignored; it is pinned here as the sole named exception
and the final response after it is checked live.

Static audit first (with synthetic negative controls,
so a broken checker cannot pass vacuously), then live
socket checks. Headers only: owner impersonation
remains unsolved and still needs real auth.
"""
import os
import pathlib
import re
import socket
import subprocess
import time
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
PORT = 18214
DB = "/tmp/teamchat-security14-response-headers.db"
BASE = f"http://127.0.0.1:{PORT}"

# The only write_all(c, ...) call sites allowed in
# teamserver.c: header block + body inside
# send_resp_status_extra, plus the 100 Continue interim.
ALLOWED_WRITES = ["h", "body",
                  '"HTTP/1.1 100 Continue\\r\\n\\r\\n"']


def audit(src):
    problems = []
    writes = re.findall(r"\bwrite_all\s*\(\s*c\s*,\s*([^,)]+)",
                        src)
    if writes != ALLOWED_WRITES:
        problems.append("write_all call sites %r != allowed %r"
                        % (writes, ALLOWED_WRITES))
    raw = re.findall(r"(?<![\w.])write\s*\(\s*c\s*,", src)
    if len(raw) != 1:
        problems.append("raw write(c, ...) count %d != 1 "
                        "(inside write_all only)" % len(raw))
    # Both snprintf passes of the one formatter append the
    # security header block; nowhere else may.
    if src.count("tc_security_headers()") != 2:
        problems.append("tc_security_headers() count %d != 2"
                        % src.count("tc_security_headers()"))
    # Status-line literals: the formatter's two passes and
    # the 100 Continue interim, nothing hand-rolled.
    if len(re.findall(r'"HTTP/1\.1 ', src)) != 3:
        problems.append("status-line literal count %d != 3"
                        % len(re.findall(r'"HTTP/1\.1 ', src)))
    return problems


# Synthetic controls: a bypass write, a raw socket write
# and a dropped header append must each be flagged.
good = ('write_all(c,h,hn); write_all(c,body,blen);'
        'write_all(c,"HTTP/1.1 100 Continue\\r\\n\\r\\n",25);'
        'n=write(c,b,l); tc_security_headers();'
        'tc_security_headers(); "HTTP/1.1 %d"; "HTTP/1.1 %d";')
assert audit(good) == [], audit(good)
assert audit(good + "write_all(c,evil,1);"), "bypass missed"
assert audit(good + "write(c,evil,1);"), "raw write missed"
assert audit(good.replace("tc_security_headers();", "", 1)), \
    "dropped header append missed"

src = (ROOT / "teamserver.c").read_text()
problems = audit(src)
assert not problems, problems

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

WANT = {
    "x-content-type-options": "nosniff",
    "x-frame-options": "DENY",
    "referrer-policy": "no-referrer",
    "cache-control": "no-store",
    "cross-origin-opener-policy": "same-origin",
    "cross-origin-resource-policy": "same-origin",
}


def check(resp, want_status):
    head, _, body = resp.partition("\r\n\r\n")
    status = int(head.split(" ", 2)[1])
    assert status == want_status, (status, head)
    fields = {}
    for ln in head.split("\r\n")[1:]:
        name, _, value = ln.partition(":")
        fields.setdefault(name.strip().lower(), []).append(
            value.strip())
    for name, want in WANT.items():
        assert fields.get(name) == [want], (name, fields, head)
    csp = fields.get("content-security-policy", [])
    assert len(csp) == 1 and csp[0].startswith(
        "default-src 'self'"), (csp, head)
    assert "frame-ancestors 'none'" in csp[0], csp
    assert "object-src 'none'" in csp[0], csp
    pp = fields.get("permissions-policy", [])
    assert len(pp) == 1 and "camera=()" in pp[0] \
        and "microphone=()" in pp[0], (pp, head)
    return head, body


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

    # Success, routing errors, method refusal.
    check(raw(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n"), 200)
    check(raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n"),
          200)
    check(raw(b"GET /no-such-route HTTP/1.1\r\nHost: x\r\n\r\n"),
          404)
    head, _ = check(raw(b"DELETE /api/rooms HTTP/1.1\r\n"
                        b"Host: x\r\n\r\n"), 405)
    assert "allow: get" in head.lower(), head
    # Early guard rejects, before any handler runs.
    check(raw(b"GET / HTTP/9.9\r\nHost: x\r\n\r\n"), 400)
    check(raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
              b"Transfer-Encoding: chunked\r\n\r\n"), 400)
    check(raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
              b"Origin: http://evil.example\r\n"
              b"Content-Length: 0\r\n\r\n"), 403)
    check(raw(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
              b"Content-Type: application/json\r\n"
              b"Content-Length: 0\r\n\r\n"), 415)
    check(raw(b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n"
              b"Expect: banana\r\n\r\n"), 417)
    # HEAD error: headers complete, body bytes suppressed.
    head, body = check(raw(b"HEAD /no-such-route HTTP/1.1\r\n"
                           b"Host: x\r\n\r\n"), 404)
    assert body == "", repr(body)
    assert "content-length: 0" not in head.lower(), head

    # The sole interim exception: 100 Continue carries no
    # content; the final response after it is complete.
    form = b"room=lab&agent=security14probe&body=hi"
    s = socket.create_connection(("127.0.0.1", PORT), timeout=5)
    try:
        s.sendall(b"POST /api/post HTTP/1.1\r\nHost: x\r\n"
                  b"Expect: 100-continue\r\n"
                  b"Content-Length: "
                  + str(len(form)).encode() + b"\r\n\r\n")
        interim = b""
        while b"\r\n\r\n" not in interim:
            part = s.recv(4096)
            assert part, "no interim response"
            interim += part
        assert interim.startswith(b"HTTP/1.1 100"), interim
        assert b"content-length" not in interim.lower(), interim
        s.sendall(form)
        s.shutdown(socket.SHUT_WR)
        out = interim.split(b"\r\n\r\n", 1)[1]
        while True:
            part = s.recv(4096)
            if not part:
                break
            out += part
        check(out.decode(errors="replace"), 200)
    finally:
        s.close()

    print("security14-response-headers-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
