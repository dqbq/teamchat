/* db default-cache-size guard module
   (db-37): read-only unexpected-default-
   cache-size audit. db.c never sets
   PRAGMA default_cache_size, so a database
   it creates keeps SQLite's own default
   (-2000, i.e. about 2000 KiB of page
   cache): no suggested page-cache size is
   stamped into the file header at offset
   48 for whoever opens it next. No other guard
   looks at the setting: the pragma guard
   (db-01) reads the four per-connection
   settings db.c applies at open
   (journal_mode, busy_timeout, synchronous,
   foreign_keys) and not this persistent
   header field, the auto-vacuum (db-33),
   encoding (db-34), application-id (db-35)
   and page-size (db-36) guards read only
   their own header fields, and every schema
   facet guard reads tables, indexes or
   triggers, none of which the stamp
   disturbs. So a database another tool
   tuned with PRAGMA default_cache_size=N
   (a deprecated pragma, but the value it
   writes persists in the header across
   connections) passes every facet while
   carrying a foreign cache suggestion
   db.c never made. The open path never
   clears it, so the drift is permanent
   until an operator is told. SQLite
   exposes the fact directly as PRAGMA
   default_cache_size, so this module reads
   that one value: no header parsing. It
   only reports; it never sets the pragma
   or repairs. Caller owns the handle. */
#ifndef TC_DB_DEFAULT_CACHE_SIZE_GUARD_DB37_H
#define TC_DB_DEFAULT_CACHE_SIZE_GUARD_DB37_H
#include <sqlite3.h>

/* Return codes for
   tc_db_default_cache_size_guard_check. */
#define TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK       0
#define TC_DB_DEFAULT_CACHE_SIZE_GUARD_EINVAL  (-1)
#define TC_DB_DEFAULT_CACHE_SIZE_GUARD_ESQLITE (-2)

/* The only default_cache_size db.c leaves
   behind: SQLite's own default. Any other
   value is a stamp db.c never writes. */
#define TC_DB_DEFAULT_CACHE_SIZE_DEFAULT (-2000L)

typedef struct {
    long default_cache_size;
} tc_db_default_cache_size_guard;

/* Fill *out with the database's
   default_cache_size as SQLite reports it.
   *out is zeroed first, so on failure it
   reads 0 rather than stale data, which
   the problems count then names.
   Read-only: the no-argument PRAGMA form
   only queries. */
int tc_db_default_cache_size_guard_check(
        sqlite3 *db,
        tc_db_default_cache_size_guard *out);

/* 1 when the stamp is not the default, 0
   when it is, or -1 when guard is NULL. */
long tc_db_default_cache_size_guard_problems(
        const tc_db_default_cache_size_guard *guard);

#endif
