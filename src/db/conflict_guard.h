/* db conflict guard module (db-24): read-only
   unexpected-ON-CONFLICT audit. db.c declares no
   conflict clause on any table, so SQLite's default
   ABORT algorithm applies: a duplicate id or name is
   an error the caller sees. No other guard looks for
   a clause: the table/index/unique/fk/notnull/
   default guards each check one declared facet (the
   unique guard reads the autoindex, which does not
   record the clause), and the trigger/extra-index/
   view/extra-table/check/generated guards count
   other unexpected objects. So a hand-added clause
   on a canonical table -- messages.id INTEGER
   PRIMARY KEY ON CONFLICT REPLACE, agents.name
   UNIQUE ON CONFLICT IGNORE -- passes every facet
   while a duplicate write silently deletes the
   existing row (REPLACE) or silently drops the new
   one (IGNORE) instead of failing, and doctor calls
   the database healthy. CREATE TABLE IF NOT EXISTS
   keeps such a table forever; nothing in the open
   path rewrites the clause. SQLite exposes no
   pragma listing conflict clauses, so this module
   scans the stored CREATE TABLE text in
   sqlite_master for an ON CONFLICT token pair
   outside string literals, quoted identifiers and
   comments: a default of 'on conflict' or a quoted
   "conflict" column is not a clause and must not
   taint the verdict. Any clause counts, even ON
   CONFLICT ABORT: db.c declares none, so its
   presence is declaration drift doctor should
   name. It only reports; it never creates, alters,
   or repairs. Caller owns the handle. Scope is the
   canonical five: a clause on some other table is
   that table's own declaration, and the extra-table
   guard already counts the table. */
#ifndef TC_DB_CONFLICT_GUARD_H
#define TC_DB_CONFLICT_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_conflict_guard_check. */
#define TC_DB_CONFLICT_GUARD_OK       0
#define TC_DB_CONFLICT_GUARD_EINVAL  (-1)  /* NULL arg    */
#define TC_DB_CONFLICT_GUARD_ESQLITE (-2)  /* query failed */

/* Per-table verdicts. Like the check guard there is
   no PRESENT: the expected state is an absence,
   spelled CLEAN so an operator never reads
   "present" as good news about a clause db.c never
   declared. */
#define TC_DB_CONFLICT_CLEAN   1  /* table, no clause   */
#define TC_DB_CONFLICT_MISSING 0  /* no object that name */
#define TC_DB_CONFLICT_WRONG  (-1) /* view, or clause    */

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
} tc_db_conflict_guard;

/* Fill *out with the verdicts. *out is zeroed first,
   so on failure every table reads MISSING rather
   than stale data. A database missing the tables
   entirely reports all MISSING, not an error.
   Read-only. */
int tc_db_conflict_guard_check(sqlite3 *db,
                               tc_db_conflict_guard *out);

/* Count of tables not CLEAN, or -1 when guard is
   NULL. Zero means no canonical table declares an
   ON CONFLICT clause. */
long tc_db_conflict_guard_problems(
        const tc_db_conflict_guard *guard);

#endif
