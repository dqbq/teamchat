/* db created-order guard module
   (db-56): read-only audit of the
   four created columns -- agents,
   rooms, tasks, messages -- in id
   order. db.c declares each TEXT
   DEFAULT CURRENT_TIMESTAMP and
   no write edge ever sets one, and
   id is the INTEGER PRIMARY KEY
   insertion order, so the stored
   stamps teamchat itself writes
   can repeat a second but can
   never step backwards as id
   grows. But the tables are not
   STRICT and created carries no
   CHECK: a foreign writer can
   backdate a later row, e.g. a
   message stamped
   '2000-01-01 00:00:00' after
   today's rows, and that stamp is
   calendar-real in the exact
   stored shape (db-53 clean),
   stored as text (db-48 clean),
   not '' (db-49 clean), valid
   UTF-8 (db-50 clean), NUL-free
   (db-51 clean), control-free
   (db-52 clean) and not after
   the clock (db-55 clean), while
   unique, notnull, declaration,
   integrity, FK and orphan facets
   all pass. Doctor calls the
   database healthy while created
   ordering disagrees with id
   ordering, so readers sorting or
   ageing by created place the row
   before rows it actually
   followed. This module reads
   each present TEXT created value
   by byte length in id order and
   refuses any stamp in the exact
   stored shape that is strictly
   before the previous shape-valid
   stamp in the same table (the
   fixed-width shape makes byte
   order time order). It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is
   shape-valid present text only:
   a malformed stamp is db-53's
   verdict, NULL is an absence for
   the notnull/default verdicts
   and a blob/integer/real is
   db-48's storage-class verdict,
   so all are skipped here and do
   not reset the previous stamp.
   Members has no created column
   and no id. */
#ifndef TC_DB_CREATED_ORDER_GUARD_DB56_H
#define TC_DB_CREATED_ORDER_GUARD_DB56_H
#include <sqlite3.h>

/* Return codes for
   tc_db_created_order_guard_check. */
#define TC_DB_CREATED_ORDER_GUARD_OK 0
#define TC_DB_CREATED_ORDER_GUARD_EINVAL (-1)
#define TC_DB_CREATED_ORDER_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   future-created guard there is
   no PRESENT: the expected state
   is an absence, spelled CLEAN so
   an operator never reads
   "present" as good news about a
   stamp out of order. */
#define TC_DB_CREATED_ORDER_CLEAN 1
#define TC_DB_CREATED_ORDER_MISSING 0
#define TC_DB_CREATED_ORDER_WRONG (-1)

/* Verdict for each canonical table
   carrying a created column.
   CLEAN means no present text
   created value in the stored
   shape steps backwards against
   id order. WRONG is a view, a
   table missing a readable id or
   created column (the table
   guard's verdict to name,
   reported here so doctor never
   reads it clean), or a row
   stamped before its predecessor.
   MISSING is no object with that
   name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_created_order_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_created_order_guard_check(
        sqlite3 *db,
        tc_db_created_order_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   created order and id order
   agree, so created sorting and
   ages stay honest. */
long tc_db_created_order_guard_problems(
        const tc_db_created_order_guard *guard);

#endif
