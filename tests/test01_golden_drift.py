#!/usr/bin/env python3
"""Golden-fixture drift guard (test-01).

The step-0 golden files freeze CLI/API behaviour, but a fixture can itself
go stale: if the API line shape changes in src/api (api-02's single truth)
and nobody updates tests/golden/, the byte-for-byte diff in run.sh would
fail for the wrong reason -- or worse, someone "fixes" it by pasting new
output without checking the shape contract. This guard validates the
fixtures against the shape contract itself:

  * message lines:  #<id> [>reply] <agent>: <body>, ids sequential from 1,
    reply parent must be an earlier message id
  * CLI read lines mirror the API message lines exactly
  * room line message count matches the frozen message count
  * agent/task/room lines match their plain-text shapes (task
    lines carry the [task#<id>] row-id field, api-02)
  * page markers cover the required ids/endpoints, no duplicates
  * no CRLF, tabs, trailing whitespace; every file ends with one newline

A mutated stale line is fed through the same validator as a negative
control: if the guard ever stops rejecting drift, CI goes red here.
"""

import re
import sys
from pathlib import Path

GOLDEN = Path(__file__).resolve().parent / "golden"

MSG = re.compile(r"^#(\d+)(?: >(\d+))? ([A-Za-z0-9_-]+): (.+)$")
AGENT = re.compile(r"^([A-Za-z0-9_-]+) \(([^()]+)\)$")
ROOM = re.compile(r"^([A-Za-z0-9_-]+): (.+) \((\d+) messages\)$")
TASK = re.compile(r"^([A-Za-z0-9_-]+) \[([a-z]+)\] \[task#(\d+)\] (.+)$")


def fail(msg):
    raise AssertionError(msg)


def check_text(name, text):
    if "\r" in text:
        fail(f"{name}: CRLF found, golden files are LF-only")
    if "\t" in text:
        fail(f"{name}: tab found")
    if not text.endswith("\n") or text.endswith("\n\n"):
        fail(f"{name}: must end with exactly one newline")
    for i, line in enumerate(text.splitlines(), 1):
        if line != line.rstrip():
            fail(f"{name}:{i}: trailing whitespace")
        if not line:
            fail(f"{name}:{i}: blank line inside golden fixture")


def parse_messages(lines, source):
    seen = []
    for line in lines:
        m = MSG.match(line)
        if not m:
            fail(f"{source}: stale message shape: {line!r}")
        mid, reply = int(m.group(1)), m.group(2)
        if mid != len(seen) + 1:
            fail(f"{source}: message id {mid} not sequential")
        if reply is not None and int(reply) not in seen:
            fail(f"{source}: reply parent {reply} is not an earlier message")
        seen.append(mid)
    if not seen:
        fail(f"{source}: no message lines frozen")
    return seen


def validate(files):
    for name, text in files.items():
        check_text(name, text)

    api_msgs = files["api-messages.txt"].splitlines()
    ids = parse_messages(api_msgs, "api-messages.txt")

    # CLI read output (<ts> | #id ...) must mirror the API lines exactly.
    cli_read = [ln.split(" | ", 1)[1] for ln in files["cli.txt"].splitlines()
                if ln.startswith("<ts> | ")]
    if cli_read != api_msgs:
        fail(f"cli.txt read lines drift from api-messages.txt: {cli_read!r}")

    agents = set()
    for line in files["api-agents.txt"].splitlines():
        m = AGENT.match(line)
        if not m:
            fail(f"api-agents.txt: stale agent shape: {line!r}")
        agents.add(m.group(1))

    for line in api_msgs:
        author = MSG.match(line).group(3)
        if author not in agents:
            fail(f"api-messages.txt: author {author} missing from api-agents.txt")

    rooms = {}
    for line in files["api-rooms.txt"].splitlines():
        m = ROOM.match(line)
        if not m:
            fail(f"api-rooms.txt: stale room shape: {line!r}")
        rooms[m.group(1)] = int(m.group(3))
    if rooms.get("lab") != len(ids):
        fail(f"api-rooms.txt: lab count {rooms.get('lab')} != {len(ids)} frozen messages")

    for line in files["api-tasks.txt"].splitlines():
        m = TASK.match(line)
        if not m:
            fail(f"api-tasks.txt: stale task shape: {line!r}")
        if m.group(1) not in agents:
            fail(f"api-tasks.txt: assignee {m.group(1)} missing from api-agents.txt")

    markers = files["page-markers.txt"].splitlines()
    if len(markers) != len(set(markers)):
        fail("page-markers.txt: duplicate marker")
    for required in ("id=rooms", "id=log", "id=agents", "id=tasks",
                     "/api/rooms", "/api/agents", "/api/messages?room=", "/api/post"):
        if required not in markers:
            fail(f"page-markers.txt: required marker {required} dropped")


def main():
    names = ["cli.txt", "api-agents.txt", "api-messages.txt",
             "api-rooms.txt", "api-tasks.txt", "page-markers.txt"]
    files = {n: (GOLDEN / n).read_text(encoding="utf-8") for n in names}
    validate(files)

    # Negative control: a drifted shape must be rejected, not waved through.
    stale = dict(files)
    stale["api-messages.txt"] = files["api-messages.txt"].replace(
        "#1 prover:", "1 prover -", 1)
    try:
        validate(stale)
    except AssertionError:
        pass
    else:
        fail("negative control passed validation: guard no longer rejects drift")

    # Negative control: a task line without the [task#<id>] field
    # (pre-api-02 shape) must also be rejected.
    stale = dict(files)
    stale["api-tasks.txt"] = re.sub(r" \[task#\d+\]", "",
                                    files["api-tasks.txt"], count=1)
    try:
        validate(stale)
    except AssertionError:
        pass
    else:
        fail("task negative control passed: guard accepts id-less task line")

    print("golden-drift-ok")


if __name__ == "__main__":
    try:
        main()
    except AssertionError as e:
        print(f"golden-drift FAIL: {e}", file=sys.stderr)
        sys.exit(1)
