#!/usr/bin/env python3
"""Parallel-writers regression fixture (test-02).

Fork-per-connection serving plus many individual engineers posting at
once means many processes write one SQLite database concurrently.
src/db/db.c promises WAL + busy_timeout=5000 makes that safe; this
fixture proves the promise instead of trusting the pragma:

  1. N CLI posts launched simultaneously all succeed (no
     'database is locked', no lost message),
  2. every message id is unique and the set is exactly 1..N,
  3. every body is readable back from the room afterwards,
  4. the database really is in WAL journal mode.

Distinct from c-eng-06's http_guard (malformed HTTP) and test-01's
migration_old_db (pre-reply_to schema): this guards write concurrency
only. If busy_timeout or WAL regresses, CI goes red here.
"""
import os
import re
import sqlite3
import subprocess
import threading

DB = "/tmp/teamchat-parallel-writers.db"
WRITERS = 32


def cli(*args):
    env = dict(os.environ, TEAMCHAT_DB=DB)
    return subprocess.run(["./teamchat", *args], env=env,
                          capture_output=True, text=True)


def main():
    for suffix in ("", "-wal", "-shm"):
        try:
            os.remove(DB + suffix)
        except FileNotFoundError:
            pass

    for args in (("init",),
                 ("agent", "writer", "test engineer"),
                 ("room", "lab", "parallel writers"),
                 ("assign", "lab", "writer", "post concurrently")):
        out = cli(*args)
        assert out.returncode == 0, (args, out.stdout, out.stderr)

    # Release all writers at the same instant so the posts genuinely
    # contend for the write lock instead of drifting apart.
    barrier = threading.Barrier(WRITERS)
    results = [None] * WRITERS

    def post(i):
        barrier.wait(timeout=30)
        results[i] = cli("post", "lab", "writer", "parallel-msg-%02d" % i)

    threads = [threading.Thread(target=post, args=(i,))
               for i in range(WRITERS)]
    for t in threads:
        t.start()
    for t in threads:
        t.join(timeout=60)
    assert all(not t.is_alive() for t in threads), "writer thread hung"

    ids = []
    for i, out in enumerate(results):
        assert out is not None, i
        assert out.returncode == 0, (i, out.stdout, out.stderr)
        assert "locked" not in (out.stdout + out.stderr).lower(), \
            (i, out.stdout, out.stderr)
        m = re.search(r"#(\d+)\b", out.stdout)
        assert m, (i, out.stdout)
        ids.append(int(m.group(1)))

    assert sorted(ids) == list(range(1, WRITERS + 1)), sorted(ids)

    read = cli("read", "lab")
    assert read.returncode == 0, (read.stdout, read.stderr)
    for i in range(WRITERS):
        assert "parallel-msg-%02d" % i in read.stdout, i
    assert read.stdout.count("parallel-msg-") == WRITERS, read.stdout

    con = sqlite3.connect(DB)
    mode = con.execute("PRAGMA journal_mode").fetchone()[0]
    count = con.execute("SELECT COUNT(*) FROM messages").fetchone()[0]
    con.close()
    assert mode == "wal", mode
    assert count == WRITERS, count

    print("parallel-writers-ok writers=%d" % WRITERS)


if __name__ == "__main__":
    main()
