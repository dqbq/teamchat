/* db reserved-header guard module
   (db-39): read-only unexpected-reserved-
   header audit. Bytes 72..91 of the
   100-byte database header are reserved
   for expansion and must be zero in
   every database SQLite writes; db.c
   never stamps them, and the sanctioned
   identity field is application_id at
   offset 68 (db-35), not this space. No
   other guard looks at these bytes: the
   pragma guard (db-01) reads the four
   per-connection settings db.c applies
   at open (journal_mode, busy_timeout,
   synchronous, foreign_keys), the
   auto-vacuum (db-33), encoding (db-34),
   application-id (db-35), page-size
   (db-36), default-cache-size (db-37)
   and schema-format (db-38) guards read
   only their own header fields, and
   every schema facet guard reads tables,
   indexes or triggers, none of which a
   foreign stamp in the reserved bytes
   disturbs -- SQLite itself ignores
   them. So a database another tool
   marked in the reserved space (or a
   header partly overwritten) passes
   every facet while carrying bytes no
   teamchat database ever carries. The
   open path never clears them, so the
   drift is permanent until an operator
   is told. No pragma reports them, so
   this module reads the 20 header bytes
   at offset 72 of the main database
   file directly and counts how many
   are still zero. It only reports; it
   never clears or repairs. Caller owns
   the handle. */
#ifndef TC_DB_RESERVED_HEADER_GUARD_DB39_H
#define TC_DB_RESERVED_HEADER_GUARD_DB39_H
#include <sqlite3.h>

/* Return codes for
   tc_db_reserved_header_guard_check. */
#define TC_DB_RESERVED_HEADER_GUARD_OK       0
#define TC_DB_RESERVED_HEADER_GUARD_EINVAL  (-1)
#define TC_DB_RESERVED_HEADER_GUARD_ESQLITE (-2)

/* The only zero-byte count db.c leaves
   behind: all 20 reserved bytes zero.
   Any other count is a stamp db.c
   never writes. */
#define TC_DB_RESERVED_HEADER_ZERO_EXPECTED 20L

typedef struct {
    long zero_bytes;
} tc_db_reserved_header_guard;

/* Fill *out with the number of zero
   bytes among header bytes 72..91 of
   the main database file. *out is
   zeroed first, so on failure it reads
   0 rather than stale data, which the
   problems count then names. A database
   with no readable main file header
   fails closed with ESQLITE. Read-only:
   the bytes are read through the SQLite
   VFS xRead method, so the module needs
   no stdio of its own. */
int tc_db_reserved_header_guard_check(
        sqlite3 *db,
        tc_db_reserved_header_guard *out);

/* 1 when not all 20 reserved bytes are
   zero, 0 when they are, or -1 when
   guard is NULL. */
long tc_db_reserved_header_guard_problems(
        const tc_db_reserved_header_guard *guard);

#endif
