#!/usr/bin/env python3
"""Silent no-response audit (security-15).

security-14 pinned the single final-response send path,
but that path could still answer nothing at all:
send_resp_status_extra returned silently when its
sizing snprintf failed (hn<0) and when malloc for the
header block failed, so the client saw a bare close
with no status -- indistinguishable from a network
drop, and untruthful about a server-side failure.

Every header input is bounded (date[48], ctype[96],
allow[40] or NULL extra, the fixed security block;
worst header ~1KB), so the heap was never needed.
The formatter now formats into a stack buffer and, on
a format/truncation failure, retries through the same
formatter as a truthful 500. This guard pins: no
malloc, no bare return and a 500 fallback inside the
formatter, with synthetic negative controls, then live
checks that normal replies stay complete and exact.

Named remaining gap, not fixed here: dyn_addn still
_exit(1)s on realloc failure while a response body is
being built, which is also a silent close; fixing it
needs error propagation (or socket awareness) through
every dyn caller, a separate slice. Headers/failure
truthfulness only: owner impersonation remains
unsolved and still needs real auth.
"""
import os
import pathlib
import re
import socket
import subprocess
import time
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent.parent
PORT = 18215
DB = "/tmp/teamchat-security15-silent-response.db"
BASE = f"http://127.0.0.1:{PORT}"


def formatter(src):
    start = src.index("static void send_resp_status_extra")
    end = src.index("static void send_resp_status(", start)
    return src[start:end]


def audit(fn):
    problems = []
    if "malloc" in fn:
        problems.append("malloc back in formatter: its "
                        "failure was a silent no-response")
    if re.search(r"\breturn\b", fn):
        problems.append("bare return in formatter: a "
                        "silent no-response path")
    if "char h[2048];" not in fn:
        problems.append("stack header buffer missing/"
                        "resized without re-audit")
    if "hn<0||hn>=(int)sizeof h" not in fn:
        problems.append("format/truncation failure not "
                        "detected before writing")
    if '"internal error"' not in fn or \
            "tc_api_status_reason(500)" not in fn:
        problems.append("truthful 500 fallback missing")
    if fn.count("snprintf(h,sizeof h,") != 2:
        problems.append("expected primary + fallback "
                        "format passes, got %d"
                        % fn.count("snprintf(h,sizeof h,"))
    return problems


# Synthetic controls: each silent shape must be flagged.
good = ('char h[2048]; int hn=snprintf(h,sizeof h,"x");'
        'if(hn<0||hn>=(int)sizeof h){body="internal error";'
        'hn=snprintf(h,sizeof h,"y",tc_api_status_reason(500));}')
assert audit(good) == [], audit(good)
assert audit(good + "char *p=malloc(1);"), "malloc missed"
assert audit(good + "if(!p) return;"), "silent return missed"
assert audit(good.replace('"internal error"', '"x"')), \
    "dropped fallback missed"
assert audit(good.replace("hn<0||", "")), \
    "dropped failure check missed"

src = (ROOT / "teamserver.c").read_text()
problems = audit(formatter(src))
assert not problems, problems
# The dyn realloc exit is the named remaining silent
# path: pin its exact shape so it cannot grow quietly
# or be claimed fixed without this guard changing.
assert src.count('_exit(1)') == 1, src.count('_exit(1)')
assert 'perror("realloc");_exit(1);' in src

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
        return out
    finally:
        s.close()


def check(resp, want_status):
    head, sep, body = resp.partition(b"\r\n\r\n")
    assert sep, resp[:200]
    status = int(head.split(b" ", 2)[1])
    assert status == want_status, (status, head)
    fields = {}
    for ln in head.split(b"\r\n")[1:]:
        name, _, value = ln.partition(b":")
        fields.setdefault(name.strip().lower(), []).append(
            value.strip())
    # Exactly one security block, exact declared length:
    # a truncated/silent formatter cannot pass either.
    assert fields.get(b"x-content-type-options") == [b"nosniff"], head
    assert len(fields.get(b"content-security-policy", [])) == 1, head
    declared = int(fields[b"content-length"][0])
    return head, body, declared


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

    for req, want in (
            (b"GET / HTTP/1.1\r\nHost: x\r\n\r\n", 200),
            (b"GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n", 200),
            (b"GET /no-such-route HTTP/1.1\r\nHost: x\r\n\r\n", 404),
            (b"DELETE /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n", 405),
            (b"OPTIONS /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n", 200)):
        head, body, declared = check(raw(req), want)
        assert declared == len(body), (req, declared, len(body))
    # HEAD: declared would-be length, zero body bytes.
    head, body, declared = check(
        raw(b"HEAD /no-such-route HTTP/1.1\r\nHost: x\r\n\r\n"), 404)
    assert body == b"" and declared > 0, (body, declared)

    print("security15-silent-response-ok")
finally:
    srv.terminate()
    srv.wait(timeout=5)
