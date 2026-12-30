/* db version-valid-for guard module
   (db-40): read-only header-coherence
   audit. Bytes 24..27 of the 100-byte
   database header are the file change
   counter, incremented on every write
   transaction; bytes 92..95 are the
   version-valid-for number, which
   SQLite stamps equal to the change
   counter whenever it writes the
   header, marking the SQLITE_VERSION_
   NUMBER at bytes 96..99 as the
   library that last wrote the file.
   Every database db.c creates or
   writes therefore carries the two
   numbers equal. No other guard looks
   at them: the pragma guard (db-01)
   reads the four per-connection
   settings db.c applies at open
   (journal_mode, busy_timeout,
   synchronous, foreign_keys), the
   auto-vacuum (db-33), encoding
   (db-34), application-id (db-35),
   page-size (db-36), default-cache-
   size (db-37), schema-format (db-38)
   and reserved-header (db-39) guards
   read only their own header fields,
   and every schema facet guard reads
   tables, indexes or triggers, none
   of which a torn or foreign header
   stamp disturbs -- SQLite itself
   ignores a mismatch and simply
   treats the version number as
   invalid. So a header partly
   overwritten, or stamped by a tool
   that does not maintain the pair,
   passes every facet while carrying
   a header no teamchat database ever
   carries. The open path takes no
   write on a current database, so
   the drift survives until an
   operator is told. No pragma reports
   either number, so this module reads
   both header fields of the main
   database file directly. It only
   reports; it never repairs. Caller
   owns the handle. */
#ifndef TC_DB_VERSION_VALID_FOR_GUARD_DB40_H
#define TC_DB_VERSION_VALID_FOR_GUARD_DB40_H
#include <sqlite3.h>

/* Return codes for
   tc_db_version_valid_for_guard_check. */
#define TC_DB_VERSION_VALID_FOR_GUARD_OK       0
#define TC_DB_VERSION_VALID_FOR_GUARD_EINVAL  (-1)
#define TC_DB_VERSION_VALID_FOR_GUARD_ESQLITE (-2)

typedef struct {
    long change_counter;
    long version_valid_for;
} tc_db_version_valid_for_guard;

/* Fill *out with the change counter
   (header bytes 24..27) and the
   version-valid-for number (bytes
   92..95) of the main database file,
   both big-endian. *out is zeroed
   first, so on failure it reads 0/0
   rather than stale data. A database
   with no readable main file header
   fails closed with ESQLITE.
   Read-only: the bytes are read
   through the SQLite VFS xRead
   method, so the module needs no
   stdio of its own. */
int tc_db_version_valid_for_guard_check(
        sqlite3 *db,
        tc_db_version_valid_for_guard *out);

/* 1 when the two numbers differ, 0
   when they are equal, or -1 when
   guard is NULL. */
long tc_db_version_valid_for_guard_problems(
        const tc_db_version_valid_for_guard *guard);

#endif
