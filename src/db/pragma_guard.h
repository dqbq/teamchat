/* db pragma guard module (db-01): read-only connection audit.
   db.c applies WAL / busy_timeout=5000 / synchronous=NORMAL /
   foreign_keys=ON at open, but three of those four are
   per-connection state, not database state: any handle opened
   some other way (a future code path, a maintenance tool, a
   test) silently runs with SQLite defaults -- foreign keys
   unenforced, no busy wait under the parallel writers, full
   sync -- and nothing anywhere reports the difference. The
   health audit counts orphan rows after the fact; this guard
   catches the connection configuration that lets them in.
   Following db-02's health audit and db-01's index guard, it
   only reports; it never sets a pragma or repairs anything.
   Caller owns the handle. */
#ifndef TC_DB_PRAGMA_GUARD_H
#define TC_DB_PRAGMA_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_pragma_guard_check. */
#define TC_DB_PRAGMA_GUARD_OK       0
#define TC_DB_PRAGMA_GUARD_EINVAL  (-1)  /* NULL argument       */
#define TC_DB_PRAGMA_GUARD_ESQLITE (-2)  /* pragma query failed */

/* synchronous values as SQLite reports them. */
#define TC_DB_SYNC_OFF    0
#define TC_DB_SYNC_NORMAL 1
#define TC_DB_SYNC_FULL   2
#define TC_DB_SYNC_EXTRA  3

/* Live pragma values on one connection. journal_mode is the
   mode SQLite reports ("wal" on a file database opened by
   db.c, "memory" on :memory:, "delete" on a plain file);
   truncated to fit, NUL-terminated. */
typedef struct {
    char journal_mode[16];
    long busy_timeout_ms;
    int synchronous;
    int foreign_keys;
} tc_db_pragma_guard;

/* Fill *out with the connection's current pragma values.
   *out is zeroed first, so on failure it never carries stale
   values. Read-only: the no-argument PRAGMA forms only query,
   they change nothing on the connection or the database. */
int tc_db_pragma_guard_check(sqlite3 *db, tc_db_pragma_guard *out);

/* Count of settings weaker than db.c intends, or -1 when
   guard is NULL. Zero means the connection is configured as
   db.c left it. "Weaker", not "different": a busy_timeout
   above 5000ms or synchronous FULL/EXTRA is a deliberate
   strengthening and is not a problem; foreign_keys off,
   busy_timeout under 5000ms, synchronous OFF, and any
   journal mode other than WAL are. */
long tc_db_pragma_guard_problems(const tc_db_pragma_guard *guard);

#endif
