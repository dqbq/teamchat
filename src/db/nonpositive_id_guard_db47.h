/* db nonpositive-id guard module
   (db-47): read-only non-positive
   primary-key audit. db.c declares
   agents/rooms/tasks/messages ids
   plain INTEGER PRIMARY KEY, so
   SQLite auto-assigns a positive
   rowid on every write this binary
   makes, and the rest of the system
   assumes it: reply_to 0 is the
   no-parent sentinel, id parsing
   refuses non-positive ids, and the
   room cursor starts at 0. But an
   INTEGER PRIMARY KEY still accepts
   an explicitly inserted 0 or
   negative id from a foreign
   writer, and no other guard reads
   id values: the table guard
   (db-01) reads column name/type/
   pk slot, the fk guard (db-02)
   reads REFERENCES declarations,
   integrity/FK checks pass when a
   non-positive parent exists, and
   the orphan audit joins on the id,
   so members/tasks/messages rows
   referencing a room 0 or agent -1
   join clean and count zero. So a
   database carrying ghost rows
   under ids no write path can mint
   -- unreachable by id-addressed
   commands, colliding with the
   reply_to/cursor 0 sentinel --
   passes every facet while doctor
   calls it healthy. SQLite exposes
   the fact directly: a COUNT over
   id IS NULL OR id<=0 per table,
   no stored-text scan. It only
   reports; it never creates,
   deletes, or repairs. Caller owns
   the handle. Scope is the four id
   columns db.c declares: members
   has no id, and a non-positive
   member reference is the orphan
   audit's verdict when its parent
   is absent and this guard's
   parent-table verdict when the
   parent itself carries the
   non-positive id, so naming the
   reference too would double-count
   one fault. */
#ifndef TC_DB_NONPOSITIVE_ID_GUARD_DB47_H
#define TC_DB_NONPOSITIVE_ID_GUARD_DB47_H
#include <sqlite3.h>

/* Return codes for
   tc_db_nonpositive_id_guard_check. */
#define TC_DB_NONPOSITIVE_ID_GUARD_OK 0
#define TC_DB_NONPOSITIVE_ID_GUARD_EINVAL (-1)
#define TC_DB_NONPOSITIVE_ID_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   extra-default guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about an id db.c never
   assigns. */
#define TC_DB_NONPOSITIVE_ID_CLEAN 1
#define TC_DB_NONPOSITIVE_ID_MISSING 0
#define TC_DB_NONPOSITIVE_ID_WRONG (-1)

/* Verdict for each canonical table
   carrying an id. CLEAN means no
   row carries a NULL, zero or
   negative id. WRONG is a view, a
   table with no readable id column
   (the table guard's verdict to
   name, reported here so doctor
   never reads it clean), or a row
   with a non-positive id. MISSING
   is no object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_nonpositive_id_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_nonpositive_id_guard_check(
        sqlite3 *db,
        tc_db_nonpositive_id_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   every id is positive as db.c
   assigns. */
long tc_db_nonpositive_id_guard_problems(
        const tc_db_nonpositive_id_guard *guard);

#endif
