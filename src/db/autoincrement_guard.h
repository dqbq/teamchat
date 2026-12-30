/* db autoincrement guard module (db-25): read-only
   unexpected-AUTOINCREMENT audit. db.c declares every
   id a plain INTEGER PRIMARY KEY, so SQLite assigns
   max(rowid)+1 and may reuse the id of a deleted
   newest row. No other guard looks for the keyword:
   the table guard reads name/type/pk (identical either
   way), the unique/fk/notnull/default/check/generated/
   conflict guards each check one other facet, and the
   extra-table guard explicitly keeps SQLite's own
   sqlite_sequence -- the table AUTOINCREMENT mints --
   out of its count. So a hand-added AUTOINCREMENT on
   a canonical table passes every facet while id
   allocation silently changes (ids never reused, a
   sequence row written on every insert, and inserts
   start failing once the sequence reaches the rowid
   ceiling instead of wrapping to a free id), and
   doctor calls the database healthy. CREATE TABLE
   IF NOT EXISTS keeps such a table forever; nothing
   in the open path rewrites the declaration. SQLite
   exposes no pragma listing the keyword, so this
   module scans the stored CREATE TABLE text in
   sqlite_master for an AUTOINCREMENT token outside
   string literals, quoted identifiers and comments:
   a default of 'autoincrement' or a quoted
   "autoincrement" column is not the keyword and must
   not taint the verdict. It only reports; it never
   creates, alters, or repairs. Caller owns the
   handle. Scope is the canonical five: AUTOINCREMENT
   on some other table is that table's own
   declaration, and the extra-table guard already
   counts the table. */
#ifndef TC_DB_AUTOINCREMENT_GUARD_H
#define TC_DB_AUTOINCREMENT_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_autoincrement_guard_check. */
#define TC_DB_AUTOINCREMENT_GUARD_OK       0
#define TC_DB_AUTOINCREMENT_GUARD_EINVAL  (-1) /* NULL arg */
#define TC_DB_AUTOINCREMENT_GUARD_ESQLITE (-2) /* query failed */

/* Per-table verdicts. Like the conflict guard there
   is no PRESENT: the expected state is an absence,
   spelled CLEAN so an operator never reads "present"
   as good news about a keyword db.c never declared. */
#define TC_DB_AUTOINCREMENT_CLEAN   1  /* table, no keyword */
#define TC_DB_AUTOINCREMENT_MISSING 0  /* no object that name */
#define TC_DB_AUTOINCREMENT_WRONG  (-1) /* view, or keyword */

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
} tc_db_autoincrement_guard;

/* Fill *out with the verdicts. *out is zeroed first,
   so on failure every table reads MISSING rather
   than stale data. A database missing the tables
   entirely reports all MISSING, not an error.
   Read-only. */
int tc_db_autoincrement_guard_check(
        sqlite3 *db, tc_db_autoincrement_guard *out);

/* Count of tables not CLEAN, or -1 when guard is
   NULL. Zero means no canonical table declares
   AUTOINCREMENT. */
long tc_db_autoincrement_guard_problems(
        const tc_db_autoincrement_guard *guard);

#endif
