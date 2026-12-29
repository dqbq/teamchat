#!/usr/bin/env python3
"""test-02 guard: /api/message-times edges c-eng-06 left unpinned.

ceng06_message_times.py pins the main contract (exact ISO lines,
malformed/NULL omitted, since cursor, limit-alone latest N,
unknown room empty, invalid pagination 400, POST 405). This guard
pins the edges around it, where a day-divider client grouping by
reader-local day would silently lose or misplace a divider:

- cross-room isolation: interleaved ids from another room never
  leak into a room's times, and do not consume its since/limit
  budget (the cursor is a global id, the page is per-room);
- since=0 is a valid cursor (first page ascending), not absent
  (latest page): with limit=2 the two readings differ;
- limit counts rows scanned in the latest-N branch too: a
  malformed row inside the latest window shortens the page
  instead of the server reaching further back to fill it;
- limit=0 clamps to the pagination minimum (1), limit above the
  maximum clamps instead of 400ing;
- the room value is url-decoded (l%61b is lab), and a duplicate
  room parameter keeps the first occurrence, so a later value
  cannot redirect the page to another room.
"""
import os, sqlite3, subprocess, time, urllib.request, signal
DB = '/tmp/test02-message-times-edge.db'; PORT = 18153
for suf in ('', '-wal', '-shm'):
    try: os.remove(DB + suf)
    except FileNotFoundError: pass
env = dict(os.environ, TEAMCHAT_DB=DB)
subprocess.run(['./teamchat', 'init'], env=env, check=True, capture_output=True)
subprocess.run(['./teamchat', 'agent', 'test02', 'engineer'],
               env=env, check=True, capture_output=True)
for room in ('lab', 'other'):
    subprocess.run(['./teamchat', 'room', room, room],
                   env=env, check=True, capture_output=True)
    # assign makes test02 a member; CLI post refuses non-members
    subprocess.run(['./teamchat', 'assign', room, 'test02', 'edge check'],
                   env=env, check=True, capture_output=True)
# Interleaved posts: lab ids 1,3,5,6 and other ids 2,4,7.
for room, text in [('lab', 'lab 1'), ('other', 'other 1'),
                   ('lab', 'lab 2'), ('other', 'other 2'),
                   ('lab', 'lab 3'), ('lab', 'lab 4'),
                   ('other', 'other 3')]:
    subprocess.run(['./teamchat', 'post', room, 'test02', text],
                   env=env, check=True, capture_output=True)
con = sqlite3.connect(DB)
con.executemany('UPDATE messages SET created=? WHERE id=?', [
    ('2026-12-29 23:00:00', 1),
    ('2026-12-29 23:30:00', 2),
    ('2026-12-30 01:00:00', 3),
    ('2026-12-30 01:30:00', 4),
    ('garbage', 5),
    ('2026-12-30 02:00:00', 6),
    ('2026-12-30 02:30:00', 7),
])
con.commit(); con.close()
srv = subprocess.Popen(['./teamserver', str(PORT)], env=env)
try:
    base = f'http://127.0.0.1:{PORT}'
    for _ in range(50):
        try: urllib.request.urlopen(base + '/api/rooms', timeout=1); break
        except Exception: time.sleep(0.1)

    def get(query):
        return urllib.request.urlopen(
            base + '/api/message-times?' + query).read().decode()

    lab = ('#1 2026-12-29T23:00:00Z\n'
           '#3 2026-12-30T01:00:00Z\n'
           '#6 2026-12-30T02:00:00Z\n')
    other = ('#2 2026-12-29T23:30:00Z\n'
             '#4 2026-12-30T01:30:00Z\n'
             '#7 2026-12-30T02:30:00Z\n')

    # Cross-room isolation: no leaked ids, malformed #5 omitted.
    assert get('room=lab') == lab, repr(get('room=lab'))
    assert get('room=other') == other, repr(get('room=other'))

    # since=0 is a cursor, not absent: first page ascending, and
    # other-room id 2 does not consume lab's limit budget.
    assert get('room=lab&since=0&limit=2') == (
        '#1 2026-12-29T23:00:00Z\n'
        '#3 2026-12-30T01:00:00Z\n'), repr(get('room=lab&since=0&limit=2'))

    # Latest-N branch: limit counts rows scanned, so malformed #5
    # inside the latest-2 window shortens the page to just #6;
    # the server does not reach back to #3 to fill it.
    assert get('room=lab&limit=2') == '#6 2026-12-30T02:00:00Z\n', \
        repr(get('room=lab&limit=2'))

    # limit clamps at both ends of the pagination contract:
    # 0 -> minimum 1 (latest row only), oversized -> maximum,
    # neither is a 400.
    assert get('room=lab&limit=0') == '#6 2026-12-30T02:00:00Z\n', \
        repr(get('room=lab&limit=0'))
    assert get('room=lab&limit=999') == lab, repr(get('room=lab&limit=999'))

    # Room value is url-decoded; duplicate room keeps the first.
    assert get('room=l%61b') == lab, repr(get('room=l%61b'))
    assert get('room=lab&room=other') == lab, \
        repr(get('room=lab&room=other'))

    print('test02-message-times-edge-ok')
finally:
    srv.send_signal(signal.SIGTERM)
