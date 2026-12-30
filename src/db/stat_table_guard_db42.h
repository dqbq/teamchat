/* db stat-table guard module
   (db-42): read-only unexpected-
   ANALYZE-statistics audit. db.c
   never runs ANALYZE, so a database
   it creates carries no sqlite_stat1
   (or sqlite_stat4, on STAT4 builds)
   table: the query planner works
   from its built-in estimates, not
   from statistics another tool
   gathered at some past row count.
   No other guard looks for these
   tables: the extra-table guard
   (db-21) deliberately excludes
   every sqlite_* table as internal
   bookkeeping, the autoincrement
   guard (db-25) owns sqlite_sequence
   only through the AUTOINCREMENT
   keyword, and every other facet
   guard reads a declared schema
   facet or counts a different
   object type. So a database another
   tool ran ANALYZE on passes every
   facet while stale statistics steer
   the planner -- and keep steering
   it as rows grow, because nothing
   in the open path re-runs ANALYZE
   or drops the tables. Doctor must
   name the claim instead. This
   module only counts; it never runs
   ANALYZE, drops, or repairs.
   Caller owns the handle. Scope is
   persistent tables in
   sqlite_master: a TEMP table lives
   in another connection's temp
   schema and is invisible here by
   construction. */
#ifndef TC_DB_STAT_TABLE_GUARD_DB42_H
#define TC_DB_STAT_TABLE_GUARD_DB42_H
#include <sqlite3.h>

/* Return codes for
   tc_db_stat_table_guard_check. */
#define TC_DB_STAT_TABLE_GUARD_OK       0
#define TC_DB_STAT_TABLE_GUARD_EINVAL  (-1)
#define TC_DB_STAT_TABLE_GUARD_ESQLITE (-2)

/* The expected state is an absence
   -- zero -- spelled as a count so
   an operator sees how many
   statistics tables exist (one for
   sqlite_stat1 alone, two when a
   STAT4 build also wrote
   sqlite_stat4), never a "present"
   that could read as good news. */
typedef struct {
    long stat_tables;
} tc_db_stat_table_guard;

/* Fill *out with the count of
   persistent sqlite_stat1 /
   sqlite_stat4 tables in the main
   schema. *out is zeroed first, so
   on failure it reads zero rather
   than stale data. A database with
   no tables at all reports zero,
   not an error: absence of the
   schema is the table guard's
   verdict to give, not this one's.
   Names match case-insensitively,
   as SQLite itself resolves them.
   Read-only. */
int tc_db_stat_table_guard_check(
        sqlite3 *db,
        tc_db_stat_table_guard *out);

/* Count of statistics tables, or
   -1 when guard is NULL. Zero
   means no ANALYZE statistics are
   stored. Each table is one
   problem: stat1 and stat4 are two
   stored claims, not one shared
   fault. */
long tc_db_stat_table_guard_problems(
        const tc_db_stat_table_guard *guard);

#endif
