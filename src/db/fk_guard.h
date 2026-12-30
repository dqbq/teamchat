/* db fk guard module (db-02): read-only foreign-key audit.
   db.c declares REFERENCES rooms(id)/agents(id) on members,
   tasks and messages and turns foreign_keys=ON, but CREATE
   TABLE IF NOT EXISTS silently keeps a pre-existing table of
   the same name declared without those references -- then the
   pragma enforces nothing and orphan rows land freely. The
   table guard checks columns/types/pk and the health audit
   counts orphans already present; neither names a table whose
   references themselves are missing or point elsewhere. This
   module only reports; it never creates, alters, or repairs.
   Caller owns the handle. */
#ifndef TC_DB_FK_GUARD_H
#define TC_DB_FK_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_fk_guard_check. */
#define TC_DB_FK_GUARD_OK       0
#define TC_DB_FK_GUARD_EINVAL  (-1)  /* NULL argument        */
#define TC_DB_FK_GUARD_ESQLITE (-2)  /* pragma query failed  */

/* Per-table verdicts. */
#define TC_DB_FK_PRESENT  1  /* exact room+agent references   */
#define TC_DB_FK_MISSING  0  /* no object with that name      */
#define TC_DB_FK_WRONG   (-1) /* view, or references differ   */

/* Verdict for each table db.c declares references on. PRESENT
   means exactly two single-column foreign keys, in any order:
   room_id -> rooms(id) and agent_id -> agents(id), both
   NO ACTION on update and delete, match NONE -- the clauses
   db.c writes. A reference written as REFERENCES rooms with
   no target column (target NULL in the pragma) reads WRONG,
   not PRESENT: it resolves to the parent key today, but it is
   not the declaration db.c makes, and the guard must not
   false-reassure on a hand-edited schema. */
typedef struct {
    int members;
    int tasks;
    int messages;
} tc_db_fk_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every table reads MISSING rather than stale data.
   A database missing the tables entirely reports all MISSING,
   not an error: the guard answers "are the references right",
   and absent tables mean they are not. Read-only. */
int tc_db_fk_guard_check(sqlite3 *db, tc_db_fk_guard *out);

/* Count of tables not PRESENT, or -1 when guard is NULL.
   Zero means every required reference is exactly as db.c
   intends. */
long tc_db_fk_guard_problems(const tc_db_fk_guard *guard);

#endif
