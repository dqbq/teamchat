/* db payload-fraction guard module
   (db-40): read-only unexpected-payload-
   fraction audit. Bytes 21, 22 and 23
   of the 100-byte database header are
   the maximum embedded payload
   fraction, the minimum embedded
   payload fraction and the leaf payload
   fraction; the file format fixes them
   at 64, 32 and 32 in every database
   SQLite writes, and db.c never changes
   them. No other guard looks at these
   bytes: the pragma guard (db-01) reads
   the four per-connection settings db.c
   applies at open (journal_mode,
   busy_timeout, synchronous,
   foreign_keys), the auto-vacuum
   (db-33), encoding (db-34),
   application-id (db-35), page-size
   (db-36), default-cache-size (db-37),
   schema-format (db-38) and reserved-
   header (db-39) guards read only their
   own header fields, and every schema
   facet guard reads tables, indexes or
   triggers, none of which a foreign
   fraction disturbs -- SQLite derives
   its payload limits from constants,
   not from these bytes, and ignores a
   deviation. So a database another
   tool rewrote (or a header partly
   overwritten) passes every facet while
   carrying fractions no teamchat
   database ever carries. The open path
   never restores them, so the drift is
   permanent until an operator is told.
   No pragma reports them, so this
   module reads the three header bytes
   at offset 21 of the main database
   file directly. It only reports; it
   never repairs. Caller owns handle. */
#ifndef TC_DB_PAYLOAD_FRACTION_GUARD_DB40_H
#define TC_DB_PAYLOAD_FRACTION_GUARD_DB40_H
#include <sqlite3.h>

/* Return codes for
   tc_db_payload_fraction_guard_check. */
#define TC_DB_PAYLOAD_FRACTION_GUARD_OK       0
#define TC_DB_PAYLOAD_FRACTION_GUARD_EINVAL  (-1)
#define TC_DB_PAYLOAD_FRACTION_GUARD_ESQLITE (-2)

/* The only fractions db.c leaves behind:
   the file-format constants. Any other
   value is a stamp db.c never writes. */
#define TC_DB_MAX_PAYLOAD_FRACTION_EXPECTED  64L
#define TC_DB_MIN_PAYLOAD_FRACTION_EXPECTED  32L
#define TC_DB_LEAF_PAYLOAD_FRACTION_EXPECTED 32L

typedef struct {
    long max_fraction;
    long min_fraction;
    long leaf_fraction;
} tc_db_payload_fraction_guard;

/* Fill *out with header bytes 21, 22
   and 23 of the main database file.
   *out is zeroed first, so on failure
   it reads 0/0/0 rather than stale
   data, which the problems count then
   names. A database with no readable
   main file header fails closed with
   ESQLITE. Read-only: the bytes are
   read through the SQLite VFS xRead
   method, so the module needs no
   stdio of its own. */
int tc_db_payload_fraction_guard_check(
        sqlite3 *db,
        tc_db_payload_fraction_guard *out);

/* Count of fractions differing from
   64/32/32 (0..3), or -1 when guard
   is NULL. */
long tc_db_payload_fraction_guard_problems(
        const tc_db_payload_fraction_guard *guard);

#endif
