/* db created-parent guard module
   (db-57): read-only audit of the
   child created columns against
   the parents they reference --
   tasks and messages against
   their room and their agent.
   db.c stamps every created by
   the CURRENT_TIMESTAMP default
   and no write edge sets one, and
   a task or message can only be
   stored once its room and agent
   rows exist, so a child stamp
   teamchat itself writes can
   equal its parents' stamps (the
   same second) but can never
   precede either. But the tables
   are not STRICT and created
   carries no CHECK: a foreign
   writer can stamp a lone message
   '2000-01-01 00:00:00' in a room
   created today by an agent
   created today, and that stamp
   is calendar-real in the exact
   stored shape (db-53 clean),
   stored as text (db-48 clean),
   not '' (db-49 clean), valid
   UTF-8 (db-50 clean), NUL-free
   (db-51 clean), control-free
   (db-52 clean), not after the
   clock (db-55 clean) and, as the
   only row, stepping backwards
   against no predecessor (db-56
   clean), while unique, notnull,
   declaration, integrity, FK and
   orphan facets all pass. Doctor
   calls the database healthy
   while the child claims to
   predate both parents it could
   not have been posted or
   assigned without, so readers
   ageing or ordering by created
   place it before its own room
   and author existed. This module
   reads each present TEXT child
   and parent created pair by byte
   length and refuses any pair in
   the exact stored shape where
   the child stamp is strictly
   before the parent stamp (the
   fixed-width shape makes byte
   order time order). It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is
   shape-valid present text pairs
   only: a malformed stamp is
   db-53's verdict, NULL is an
   absence for the notnull/default
   verdicts, a blob/integer/real
   is db-48's storage-class
   verdict and a missing parent
   row is the orphan/FK verdict,
   so all are skipped here.
   Members has no created column. */
#ifndef TC_DB_CREATED_PARENT_GUARD_DB57_H
#define TC_DB_CREATED_PARENT_GUARD_DB57_H
#include <sqlite3.h>

/* Return codes for
   tc_db_created_parent_guard_check. */
#define TC_DB_CREATED_PARENT_GUARD_OK 0
#define TC_DB_CREATED_PARENT_GUARD_EINVAL (-1)
#define TC_DB_CREATED_PARENT_GUARD_ESQLITE (-2)

/* Per-relation verdicts. Like the
   created-order guard there is
   no PRESENT: the expected state
   is an absence, spelled CLEAN so
   an operator never reads
   "present" as good news about a
   child older than its parent. */
#define TC_DB_CREATED_PARENT_CLEAN 1
#define TC_DB_CREATED_PARENT_MISSING 0
#define TC_DB_CREATED_PARENT_WRONG (-1)

/* Verdict for each child-to-parent
   relation carrying created on
   both sides. CLEAN means no
   present text child stamp in
   the stored shape precedes its
   parent's stamp in that shape.
   WRONG is a child or parent
   that is a view, a child table
   missing a readable reference
   or created column, a parent
   table missing a readable id or
   created column (the table
   guard's verdict to name,
   reported here so doctor never
   reads it clean), or a child
   stamped before its parent.
   MISSING is no object with the
   child table's name. */
typedef struct {
    int tasks_room;
    int tasks_agent;
    int messages_room;
    int messages_agent;
} tc_db_created_parent_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every relation reads MISSING
   rather than stale data. A
   database missing the child
   tables entirely reports all
   MISSING, not an error.
   Read-only. */
int tc_db_created_parent_guard_check(
        sqlite3 *db,
        tc_db_created_parent_guard *out);

/* Count of relations not CLEAN, or
   -1 when guard is NULL. Zero
   means no child predates its
   room or agent, so created
   sorting and ages stay honest. */
long tc_db_created_parent_guard_problems(
        const tc_db_created_parent_guard *guard);

#endif
