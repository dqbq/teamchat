/* db strict guard module (db-26): read-only
   unexpected-STRICT audit. db.c declares no STRICT
   table option on any canonical table, so SQLite's
   ordinary type affinity applies: a value whose
   type differs from the column's is converted where
   it can be and stored where it cannot, never
   refused for its type alone. No other guard looks
   for the option: the table guard reads name/type/
   pk (identical either way), and the unique/fk/
   notnull/default/check/generated/conflict/
   autoincrement guards each check one other facet,
   none of which a STRICT table disturbs -- every
   canonical column type (INTEGER, TEXT) is a legal
   STRICT type, so the declaration is accepted
   as-is. So a hand-added STRICT on a canonical
   table passes every facet while writes db.c
   accepts start failing (non-numeric text into
   the INTEGER reply_to, a blob into TEXT body),
   and any
   future ADD COLUMN is constrained to STRICT type
   names, and doctor calls the database healthy.
   CREATE TABLE IF NOT EXISTS keeps such a table
   forever; nothing in the open path rewrites the
   option. SQLite exposes no pragma listing table
   options, so this module scans the stored CREATE
   TABLE text in sqlite_master for a STRICT token
   outside string literals, quoted identifiers and
   comments: a default of 'strict' or a quoted
   "strict" column is not the option and must not
   taint the verdict. It only reports; it never
   creates, alters, or repairs. Caller owns the
   handle. Scope is the canonical five: STRICT on
   some other table is that table's own declaration,
   and the extra-table guard already counts the
   table. */
#ifndef TC_DB_STRICT_GUARD_H
#define TC_DB_STRICT_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_strict_guard_check. */
#define TC_DB_STRICT_GUARD_OK       0
#define TC_DB_STRICT_GUARD_EINVAL  (-1) /* NULL arg */
#define TC_DB_STRICT_GUARD_ESQLITE (-2) /* query failed */

/* Per-table verdicts. Like the autoincrement guard
   there is no PRESENT: the expected state is an
   absence, spelled CLEAN so an operator never
   reads "present" as good news about an option
   db.c never declared. */
#define TC_DB_STRICT_CLEAN   1  /* table, no option */
#define TC_DB_STRICT_MISSING 0  /* no object that name */
#define TC_DB_STRICT_WRONG  (-1) /* view, or option */

/* Verdict for each table db.c is responsible for
   creating. WRONG covers a same-name view too: a
   view is not the table db.c intends, whatever it
   projects. Canonical names match case-insensitively,
   as SQLite itself resolves them, so a table created
   as AGENTS is judged on its own declaration, not
   read as missing. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_strict_guard;

/* Fill *out with the verdicts. *out is zeroed first,
   so on failure every table reads MISSING rather
   than stale data. A database missing the tables
   entirely reports all MISSING, not an error.
   Read-only. */
int tc_db_strict_guard_check(
        sqlite3 *db, tc_db_strict_guard *out);

/* Count of tables not CLEAN, or -1 when guard is
   NULL. Zero means no canonical table declares
   STRICT. */
long tc_db_strict_guard_problems(
        const tc_db_strict_guard *guard);

#endif
