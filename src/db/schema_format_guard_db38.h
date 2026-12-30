/* db schema-format guard module
   (db-38): read-only unexpected-schema-
   format audit. db.c never sets
   PRAGMA legacy_file_format, so a database
   it creates carries schema format 4 in
   the file header at offset 44 (the format
   that respects DESC index keys). No other
   guard looks at that field: the pragma
   guard (db-01) reads the four
   per-connection settings db.c applies at
   open (journal_mode, busy_timeout,
   synchronous, foreign_keys), the
   auto-vacuum (db-33), encoding (db-34),
   application-id (db-35), page-size
   (db-36) and default-cache-size (db-37)
   guards read only their own header
   fields, schema_version is the schema
   cookie at offset 40 rather than the
   format at 44, and every schema facet
   guard reads tables, indexes or
   triggers, none of which the format
   disturbs. So a database another tool
   created in legacy format (format 1, or
   2/3 after a partial upgrade such as
   db.c's own ALTER TABLE ADD COLUMN
   migration, which never reaches 4)
   passes every facet while its stored
   schema semantics differ from any
   database db.c creates. The open path
   never rewrites the format to 4, so the
   drift is permanent until an operator is
   told. PRAGMA legacy_file_format cannot
   report it: the pragma tells what format
   newly created databases will use, not
   the format of the current file, so this
   module reads the 4-byte big-endian
   header field at offset 44 of the main
   database file directly. It only
   reports; it never sets the pragma or
   repairs. Caller owns the handle. */
#ifndef TC_DB_SCHEMA_FORMAT_GUARD_DB38_H
#define TC_DB_SCHEMA_FORMAT_GUARD_DB38_H
#include <sqlite3.h>

/* Return codes for
   tc_db_schema_format_guard_check. */
#define TC_DB_SCHEMA_FORMAT_GUARD_OK       0
#define TC_DB_SCHEMA_FORMAT_GUARD_EINVAL  (-1)
#define TC_DB_SCHEMA_FORMAT_GUARD_ESQLITE (-2)

/* The only schema format db.c leaves
   behind: SQLite's current default. Any
   other value is a format db.c never
   creates. */
#define TC_DB_SCHEMA_FORMAT_EXPECTED 4L

typedef struct {
    long schema_format;
} tc_db_schema_format_guard;

/* Fill *out with the schema format from
   the main database file header.
   *out is zeroed first, so on failure it
   reads 0 rather than stale data, which
   the problems count then names. A
   database with no readable main file
   header fails closed with ESQLITE.
   Read-only: the bytes are read through
   the SQLite VFS xRead method, so the
   module needs no stdio of its own. */
int tc_db_schema_format_guard_check(
        sqlite3 *db,
        tc_db_schema_format_guard *out);

/* 1 when the format is not 4, 0 when it
   is, or -1 when guard is NULL. */
long tc_db_schema_format_guard_problems(
        const tc_db_schema_format_guard *guard);

#endif
