/* db deferrable guard module (db-27): read-only
   unexpected-DEFERRABLE audit. db.c declares plain
   REFERENCES rooms(id)/agents(id) clauses with no
   DEFERRABLE part, so foreign-key enforcement is
   immediate: an orphan insert fails at the
   statement that makes it. No other guard looks
   for the clause: PRAGMA foreign_key_list exposes
   parent/from/to/on_update/on_delete/match but
   has no deferrable column, so the fk guard reads
   a deferrable reference as PRESENT, and the
   table/unique/notnull/default/check/generated/
   conflict/autoincrement/strict guards each check
   one other facet, none of which a DEFERRABLE
   clause disturbs. So a hand-added REFERENCES
   ... DEFERRABLE INITIALLY DEFERRED on a canonical
   table passes every facet while enforcement
   timing silently changes: orphan rows land inside
   a transaction and only fail at COMMIT, far from
   the write that caused them, and doctor calls
   the database healthy. CREATE TABLE IF NOT
   EXISTS keeps such a table forever; nothing in
   the open path rewrites the clause. SQLite
   exposes no pragma listing it, so this module
   scans the stored CREATE TABLE text in
   sqlite_master for a DEFERRABLE token outside
   string literals, quoted identifiers and
   comments: a default of 'deferrable' or a quoted
   "deferrable" column is not the clause and must
   not taint the verdict. It only reports; it
   never creates, alters, or repairs. Caller owns
   the handle. Scope is the canonical five:
   DEFERRABLE on some other table is that table's
   own declaration, and the extra-table guard
   already counts the table. */
#ifndef TC_DB_DEFERRABLE_GUARD_H
#define TC_DB_DEFERRABLE_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_deferrable_guard_check. */
#define TC_DB_DEFERRABLE_GUARD_OK       0
#define TC_DB_DEFERRABLE_GUARD_EINVAL  (-1) /* NULL arg */
#define TC_DB_DEFERRABLE_GUARD_ESQLITE (-2) /* query failed */

/* Per-table verdicts. Like the strict guard there
   is no PRESENT: the expected state is an absence,
   spelled CLEAN so an operator never reads
   "present" as good news about a clause db.c
   never declared. */
#define TC_DB_DEFERRABLE_CLEAN   1  /* table, no clause */
#define TC_DB_DEFERRABLE_MISSING 0  /* no object that name */
#define TC_DB_DEFERRABLE_WRONG  (-1) /* view, or clause */

/* Verdict for each table db.c is responsible for
   creating. WRONG covers a same-name view too: a
   view is not the table db.c intends, whatever it
   projects. Canonical names match
   case-insensitively, as SQLite itself resolves
   them, so a table created as AGENTS is judged on
   its own declaration, not read as missing. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_deferrable_guard;

/* Fill *out with the verdicts. *out is zeroed
   first, so on failure every table reads MISSING
   rather than stale data. A database missing the
   tables entirely reports all MISSING, not an
   error. Read-only. */
int tc_db_deferrable_guard_check(
        sqlite3 *db, tc_db_deferrable_guard *out);

/* Count of tables not CLEAN, or -1 when guard is
   NULL. Zero means no canonical table declares
   DEFERRABLE. */
long tc_db_deferrable_guard_problems(
        const tc_db_deferrable_guard *guard);

#endif
