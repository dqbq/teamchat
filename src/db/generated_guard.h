/* db generated guard module (db-23): read-only
   unexpected-generated-column audit. db.c declares no
   GENERATED column on any table, and no other guard
   looks for one: the table guard reads PRAGMA
   table_info, which omits generated/hidden columns
   entirely (its own comment says so), and the index/
   unique/fk/notnull/default/check guards each check
   one declared facet while trigger/extra-index/view/
   extra-table count unexpected objects. So a hand-added
   generated column on a canonical table -- say
   messages.body_len GENERATED ALWAYS AS (length(body))
   -- passes every facet while SELECT * grows a column
   no consumer declared, positional INSERTs break, and
   the expression is evaluated on every write (a UNIQUE
   or failing expression refusing legitimate posts),
   yet doctor calls the database healthy. CREATE TABLE
   IF NOT EXISTS keeps such a table forever; nothing in
   the open path drops the column. PRAGMA table_xinfo
   does expose it: its hidden column is 2 for a VIRTUAL
   generated column, 3 for STORED, 0 for ordinary, so
   this module judges each canonical table on that flag
   alone -- an ordinary extra column stays the table
   guard's verdict, not this one's. It only reports; it
   never creates, alters, or repairs. Caller owns the
   handle. Scope is the canonical five: a generated
   column on some other table is that table's own
   declaration, and the extra-table guard already
   counts the table. */
#ifndef TC_DB_GENERATED_GUARD_H
#define TC_DB_GENERATED_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_generated_guard_check. */
#define TC_DB_GENERATED_GUARD_OK       0
#define TC_DB_GENERATED_GUARD_EINVAL  (-1)  /* NULL arg    */
#define TC_DB_GENERATED_GUARD_ESQLITE (-2)  /* query failed */

/* Per-table verdicts. Like the check guard there is no
   PRESENT: the expected state is an absence, spelled
   CLEAN so an operator never reads "present" as good
   news about a column db.c never declared. */
#define TC_DB_GENERATED_CLEAN   1  /* table, no hidden col */
#define TC_DB_GENERATED_MISSING 0  /* no object that name  */
#define TC_DB_GENERATED_WRONG  (-1) /* view, or hidden col */

/* Verdict for each table db.c is responsible for
   creating. WRONG covers a same-name view too: a view
   is not the table db.c intends, whatever columns it
   projects. Canonical names match case-insensitively,
   as SQLite itself resolves them, so a table created
   as AGENTS is judged on its own columns, not read
   as missing. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_generated_guard;

/* Fill *out with the verdicts. *out is zeroed first, so
   on failure every table reads MISSING rather than
   stale data. A database missing the tables entirely
   reports all MISSING, not an error. Read-only. */
int tc_db_generated_guard_check(sqlite3 *db,
                                tc_db_generated_guard *out);

/* Count of tables not CLEAN, or -1 when guard is NULL.
   Zero means no canonical table carries a generated
   or otherwise hidden column. */
long tc_db_generated_guard_problems(
        const tc_db_generated_guard *guard);

#endif
