/* db page-size guard module (db-36):
   read-only unexpected-page-size audit.
   db.c never sets PRAGMA page_size, so a
   database it creates keeps SQLite's
   default 4096-byte page. No other guard
   looks at the setting: the pragma guard
   (db-01) reads the four per-connection
   settings db.c applies at open
   (journal_mode, busy_timeout, synchronous,
   foreign_keys) and not this persistent
   header field, the auto-vacuum (db-33),
   encoding (db-34) and application-id
   (db-35) guards read only their own
   header fields, and every schema facet
   guard reads tables, indexes or triggers,
   none of which the page size disturbs.
   So a database created with another page
   size (chosen before the first table
   exists, or converted later with VACUUM,
   e.g. a hand-made file the schema is
   then created or copied into) passes
   every facet while its storage layout
   silently differs from every database
   db.c itself creates. The open path never
   resets it -- changing page_size on an
   existing file needs a VACUUM rebuild --
   so the drift is permanent until an
   operator is told. SQLite exposes the
   fact directly as PRAGMA page_size, so
   this module reads that one value: no
   header parsing. It only reports; it
   never sets the pragma or rebuilds.
   Caller owns the handle. */
#ifndef TC_DB_PAGE_SIZE_GUARD_DB36_H
#define TC_DB_PAGE_SIZE_GUARD_DB36_H
#include <sqlite3.h>

/* Return codes for
   tc_db_page_size_guard_check. */
#define TC_DB_PAGE_SIZE_GUARD_OK       0
#define TC_DB_PAGE_SIZE_GUARD_EINVAL  (-1)
#define TC_DB_PAGE_SIZE_GUARD_ESQLITE (-2)

/* The only page_size db.c leaves behind;
   any other value, smaller or larger, is
   a layout db.c never creates. */
#define TC_DB_PAGE_SIZE_DEFAULT 4096L

typedef struct {
    long page_size;
} tc_db_page_size_guard;

/* Fill *out with the database's page_size
   as SQLite reports it. *out is zeroed
   first, so on failure it reads 0 rather
   than stale data. Read-only: the
   no-argument PRAGMA form only queries. */
int tc_db_page_size_guard_check(
        sqlite3 *db,
        tc_db_page_size_guard *out);

/* 1 when the page_size is not 4096, 0
   when it is, or -1 when guard is NULL. */
long tc_db_page_size_guard_problems(
        const tc_db_page_size_guard *guard);

#endif
