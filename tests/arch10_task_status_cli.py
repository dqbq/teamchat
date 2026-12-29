#!/usr/bin/env python3
"""arch-10: CLI task-status wiring of tc_task_set_status.

arch-01's status transition (0.20.0, #889) was facade-only:
proven by header_test.c but unreachable from the shipped CLI,
so an engineer still could not move assigned -> working ->
done without internal SQL. `teamchat task-status <task-id>
<status>` wires it through tc_open/tc_task_get/
tc_task_set_status (api-02 agent-counts / arch-06 room-cursor
pattern). The library keeps status free-form caller
vocabulary; the CLI edge constrains it to
assigned|working|blocked|done so a typo cannot mint a new
status bucket. `tasks <room>` now prints the [task#id] field
the /api/tasks contract already carries, so the id a caller
needs is discoverable from the CLI itself. This guard seeds
its own database through the CLI and pins:

- tasks listing carries [task#id] and the id round-trips
  into task-status (assigned -> working -> done, idempotent
  done -> done), read back through the listing;
- a sibling task in the same room never moves;
- a typo status, a malformed/non-positive id, an unknown
  id and missing arguments all fail nonzero and change
  nothing;
- an owner order (status "order", seeded directly as the
  server stamps it) is refused: that status is a kind
  marker, not a lifecycle state, and "order" itself is not
  in the CLI vocabulary.
"""
import os
import re
import sqlite3
import subprocess

DB = '/tmp/arch10-task-status.db'
for suf in ('', '-wal', '-shm'):
    try:
        os.remove(DB + suf)
    except FileNotFoundError:
        pass
env = dict(os.environ, TEAMCHAT_DB=DB)


def cli(*args, ok=True):
    r = subprocess.run(['./teamchat', *args], env=env,
                       capture_output=True, text=True)
    if ok:
        assert r.returncode == 0, (args, r.returncode, r.stdout, r.stderr)
    return r


def task_rows():
    """[(agent, status, task_id, text)] from the CLI listing."""
    rows = []
    for line in cli('tasks', 'lab').stdout.splitlines():
        m = re.match(r'^(\S+) \[([a-z]+)\] \[task#(\d+)\] (.+)$', line)
        assert m, line
        rows.append((m.group(1), m.group(2), int(m.group(3)), m.group(4)))
    return rows


cli('init')
cli('agent', 'arch-10', 'architecture specialist')
cli('room', 'lab', 'upgrade lab')
cli('assign', 'lab', 'arch-10', 'wire task-status')
cli('assign', 'lab', 'arch-10', 'sibling stays put')

rows = task_rows()
assert [r[1] for r in rows] == ['assigned', 'assigned'], rows
first, sibling = rows[0][2], rows[1][2]
assert first != sibling, rows

out = cli('task-status', str(first), 'working').stdout.strip()
assert out == f'task #{first}: working', out
rows = task_rows()
assert rows[0][1] == 'working' and rows[1][1] == 'assigned', rows

out = cli('task-status', str(first), 'done').stdout.strip()
assert out == f'task #{first}: done', out
# Idempotent retry is safe (facade contract, arch-01 #889).
cli('task-status', str(first), 'done')
rows = task_rows()
assert rows[0][1] == 'done' and rows[1][1] == 'assigned', rows

# Typo status: constrained CLI vocabulary, nothing changes.
r = cli('task-status', str(sibling), 'workign', ok=False)
assert r.returncode != 0 and 'invalid status workign' in r.stderr, r
assert r.stdout == '', r.stdout
# "order" is a kind marker the server stamps, not a CLI status.
r = cli('task-status', str(sibling), 'order', ok=False)
assert r.returncode != 0 and 'invalid status order' in r.stderr, r

# Malformed / non-positive / unknown ids fail, nothing changes.
for bad in ('1x', '0', '-1', 'x1', ''):
    r = cli('task-status', bad, 'working', ok=False)
    assert r.returncode != 0, (bad, r)
    assert 'invalid task id' in r.stderr, (bad, r.stderr)
r = cli('task-status', '999999', 'working', ok=False)
assert r.returncode != 0 and 'no task #999999' in r.stderr, r
assert r.stdout == '', r.stdout

# Missing arguments fail with usage naming the command.
for args in (('task-status',), ('task-status', str(sibling))):
    r = cli(*args, ok=False)
    assert r.returncode != 0, (args, r)
    assert 'usage:' in r.stderr and 'task-status' in r.stderr, r.stderr

rows = task_rows()
assert rows[0][1] == 'done' and rows[1][1] == 'assigned', rows

# Owner order: seeded with status "order" exactly as the
# server stamps @brainGAS orders. Refused, status untouched.
con = sqlite3.connect(DB)
room_id = con.execute("SELECT id FROM rooms WHERE name='lab'").fetchone()[0]
agent_id = con.execute(
    "SELECT id FROM agents WHERE name='arch-10'").fetchone()[0]
cur = con.execute(
    "INSERT INTO tasks(room_id,agent_id,task,status) VALUES(?,?,?,?)",
    (room_id, agent_id, 'owner order text', 'order'))
order_id = cur.lastrowid
con.commit()
con.close()

r = cli('task-status', str(order_id), 'done', ok=False)
assert r.returncode != 0, r
assert 'owner order' in r.stderr, r.stderr
assert r.stdout == '', r.stdout
rows = task_rows()
assert rows[-1][1] == 'order' and rows[-1][2] == order_id, rows
assert rows[0][1] == 'done' and rows[1][1] == 'assigned', rows

print('arch10-task-status-cli-ok')
