/* db reserved-space guard module
   (db-40): read-only unexpected-
   reserved-space audit. Byte 20 of
   the 100-byte database header is
   the reserved space at the end of
   every page, in bytes: extensions
   such as encryption or checksum
   VFS layers claim it, and plain
   SQLite databases carry zero.
   db.c loads no extension and never
   sets reserve bytes, so every
   database it creates carries zero.
   No other guard looks at this byte:
   the pragma guard (db-01) reads the
   four per-connection settings db.c
   applies at open (journal_mode,
   busy_timeout, synchronous,
   foreign_keys), the auto-vacuum
   (db-33), encoding (db-34),
   application-id (db-35), page-size
   (db-36), default-cache-size
   (db-37), schema-format (db-38) and
   reserved-header (db-39) guards
   read only their own header fields,
   and every schema facet guard reads
   tables, indexes or triggers, none
   of which a reserved-space claim
   disturbs -- SQLite simply shrinks
   the usable page size and carries
   on. So a database created for an
   extension this binary does not
   load passes every facet while its
   pages reserve bytes no teamchat
   database reserves, and every write
   doctor's open path makes preserves
   the claim. No pragma reports it,
   so this module reads header byte
   20 of the main database file
   directly. It only reports; it
   never repairs. Caller owns the
   handle. */
#ifndef TC_DB_RESERVED_SPACE_GUARD_DB40_H
#define TC_DB_RESERVED_SPACE_GUARD_DB40_H
#include <sqlite3.h>

/* Return codes for
   tc_db_reserved_space_guard_check. */
#define TC_DB_RESERVED_SPACE_GUARD_OK       0
#define TC_DB_RESERVED_SPACE_GUARD_EINVAL  (-1)
#define TC_DB_RESERVED_SPACE_GUARD_ESQLITE (-2)

/* The only reserved-space count db.c
   leaves behind: none. Any other
   value is a claim db.c never makes. */
#define TC_DB_RESERVED_SPACE_EXPECTED 0L

typedef struct {
    long reserved_space;
} tc_db_reserved_space_guard;

/* Fill *out with header byte 20 of
   the main database file. *out is
   zeroed first, so on failure it
   reads 0 rather than stale data.
   A database with no readable main
   file header fails closed with
   ESQLITE. Read-only: the byte is
   read through the SQLite VFS xRead
   method, so the module needs no
   stdio of its own. */
int tc_db_reserved_space_guard_check(
        sqlite3 *db,
        tc_db_reserved_space_guard *out);

/* 1 when reserved space is nonzero,
   0 when it is zero, or -1 when
   guard is NULL. */
long tc_db_reserved_space_guard_problems(
        const tc_db_reserved_space_guard *guard);

#endif
