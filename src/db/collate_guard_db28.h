/* db collate guard module (db-28): read-only
   unexpected-COLLATE audit. db.c declares plain
   TEXT columns with no COLLATE clause, so text
   comparison, ordering and the UNIQUE indexes on
   agents.name/rooms.name all use BINARY collation:
   'Lab' and 'lab' are distinct names. No other
   guard looks for the clause: PRAGMA table_info
   exposes name/type/notnull/default/pk but no
   collation, so the table/unique/notnull/default
   guards read a COLLATE NOCASE column as PRESENT,
   and the check/generated/conflict/autoincrement/
   strict/deferrable guards each check one other
   facet, none of which a COLLATE clause disturbs.
   So a hand-added COLLATE NOCASE (or RTRIM) on a
   canonical table passes every facet while
   equality silently changes: case variants merge
   under UNIQUE, lookups match rows db.c would
   keep apart, and doctor calls the database
   healthy. CREATE TABLE IF NOT EXISTS keeps such
   a table forever; nothing in the open path
   rewrites the clause. SQLite exposes no pragma
   listing column collation for a table, so this
   module scans the stored CREATE TABLE text in
   sqlite_master for a COLLATE token outside
   string literals, quoted identifiers and
   comments: a default of 'collate' or a quoted
   "collate" column is not the clause and must
   not taint the verdict. It only reports; it
   never creates, alters, or repairs. Caller owns
   the handle. Scope is the canonical five:
   COLLATE on some other table is that table's
   own declaration, and the extra-table guard
   already counts the table. */
#ifndef TC_DB_COLLATE_GUARD_DB28_H
#define TC_DB_COLLATE_GUARD_DB28_H
#include <sqlite3.h>

/* Return codes for tc_db_collate_guard_check. */
#define TC_DB_COLLATE_GUARD_OK       0
#define TC_DB_COLLATE_GUARD_EINVAL  (-1) /* NULL arg */
#define TC_DB_COLLATE_GUARD_ESQLITE (-2) /* query failed */

/* Per-table verdicts. Like the deferrable guard
   there is no PRESENT: the expected state is an
   absence, spelled CLEAN so an operator never
   reads "present" as good news about a clause
   db.c never declared. */
#define TC_DB_COLLATE_CLEAN   1  /* table, no clause */
#define TC_DB_COLLATE_MISSING 0  /* no object that name */
#define TC_DB_COLLATE_WRONG  (-1) /* view, or clause */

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
} tc_db_collate_guard;

/* Fill *out with the verdicts. *out is zeroed
   first, so on failure every table reads MISSING
   rather than stale data. A database missing the
   tables entirely reports all MISSING, not an
   error. Read-only. */
int tc_db_collate_guard_check(
        sqlite3 *db, tc_db_collate_guard *out);

/* Count of tables not CLEAN, or -1 when guard is
   NULL. Zero means no canonical table declares
   COLLATE. */
long tc_db_collate_guard_problems(
        const tc_db_collate_guard *guard);

#endif
