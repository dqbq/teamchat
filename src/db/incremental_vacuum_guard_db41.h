/* db incremental-vacuum guard module
   (db-41): read-only unexpected-
   incremental-vacuum-flag audit.
   Bytes 64..67 of the 100-byte
   database header are the
   incremental-vacuum flag: nonzero
   only when the database is in
   incremental-vacuum mode, zero
   otherwise. db.c never sets
   PRAGMA auto_vacuum, so every
   database it creates carries zero
   here. No other guard looks at
   these bytes: the auto-vacuum
   guard (db-33) reads PRAGMA
   auto_vacuum, which SQLite derives
   from the largest-root-page field
   at bytes 52..55, so a lone
   nonzero flag at 64..67 with a
   zero largest root still reports
   auto_vacuum=none; the pragma
   guard (db-01) reads the four
   per-connection settings db.c
   applies at open (journal_mode,
   busy_timeout, synchronous,
   foreign_keys), the encoding
   (db-34), application-id (db-35),
   page-size (db-36), default-cache-
   size (db-37), schema-format
   (db-38), reserved-header (db-39)
   and reserved-space (db-40) guards
   read only their own header
   fields, and every schema facet
   guard reads tables, indexes or
   triggers, none of which a stray
   flag disturbs -- SQLite itself
   ignores it while auto-vacuum is
   off. So a database another tool
   stamped (or a header partly
   overwritten) passes every facet
   while its header claims a vacuum
   mode db.c never enables, and the
   open path never clears it, so the
   drift is permanent until an
   operator is told. No pragma
   reports the flag on its own, so
   this module reads header bytes
   64..67 of the main database file
   directly. It only reports; it
   never repairs. Caller owns the
   handle. */
#ifndef TC_DB_INCREMENTAL_VACUUM_GUARD_DB41_H
#define TC_DB_INCREMENTAL_VACUUM_GUARD_DB41_H
#include <sqlite3.h>

/* Return codes for
   tc_db_incremental_vacuum_guard_check. */
#define TC_DB_INCREMENTAL_VACUUM_GUARD_OK       0
#define TC_DB_INCREMENTAL_VACUUM_GUARD_EINVAL  (-1)
#define TC_DB_INCREMENTAL_VACUUM_GUARD_ESQLITE (-2)

/* The only flag value db.c leaves
   behind: zero, incremental vacuum
   off. Any other value is a claim
   db.c never makes. */
#define TC_DB_INCREMENTAL_VACUUM_EXPECTED 0L

typedef struct {
    long incremental_vacuum;
} tc_db_incremental_vacuum_guard;

/* Fill *out with header bytes 64..67
   of the main database file, read
   big-endian as stored. *out is
   zeroed first, so on failure it
   reads 0 rather than stale data.
   A database with no readable main
   file header fails closed with
   ESQLITE. Read-only: the bytes are
   read through the SQLite VFS xRead
   method, so the module needs no
   stdio of its own. */
int tc_db_incremental_vacuum_guard_check(
        sqlite3 *db,
        tc_db_incremental_vacuum_guard *out);

/* 1 when the flag is nonzero, 0 when
   it is zero, or -1 when guard is
   NULL. */
long tc_db_incremental_vacuum_guard_problems(
        const tc_db_incremental_vacuum_guard *guard);

#endif
