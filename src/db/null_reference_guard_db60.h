/* db null-reference guard module
   (db-60): read-only audit of the
   six reference columns for a
   stored NULL -- members, tasks
   and messages room_id/agent_id.
   Every write edge refuses a
   non-positive room/agent id and
   posting also requires
   membership, so a row teamchat
   itself writes always names its
   room and agent. But the
   references are declared
   nullable (extra-notnull db-45
   refuses tightening them) and a
   NULL foreign key is exempt
   from foreign_key_check, so a
   foreign writer can store
   room_id=NULL or agent_id=NULL
   while integrity and FK facets
   pass. The orphan audit does
   count such a row, but only
   conflated with a dangling
   non-NULL reference under
   missing_room/missing_agent:
   no doctor line names the
   stored NULL itself, so an
   operator cannot tell a row
   that names no parent (JOIN
   listings silently drop it, and
   a NULL members pair even
   duplicates past the composite
   PRIMARY KEY) from one naming
   a deleted parent. This module
   counts room_id IS NULL and
   agent_id IS NULL per table
   and refuses any. It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is the
   stored NULL alone: a dangling
   or non-integer reference is
   the orphan/FK verdict, and
   messages.reply_to is not read
   at all (NULL there is the
   legacy opener spelling db-13
   pins healthy). */
#ifndef TC_DB_NULL_REFERENCE_GUARD_DB60_H
#define TC_DB_NULL_REFERENCE_GUARD_DB60_H
#include <sqlite3.h>

/* Return codes for
   tc_db_null_reference_guard_check. */
#define TC_DB_NULL_REFERENCE_GUARD_OK 0
#define TC_DB_NULL_REFERENCE_GUARD_EINVAL (-1)
#define TC_DB_NULL_REFERENCE_GUARD_ESQLITE (-2)

/* Per-column verdicts. Like the
   null-default guard there is
   no PRESENT: the expected state
   is an absence, spelled CLEAN
   so an operator never reads
   "present" as good news about
   a row naming no parent. */
#define TC_DB_NULL_REFERENCE_CLEAN 1
#define TC_DB_NULL_REFERENCE_MISSING 0
#define TC_DB_NULL_REFERENCE_WRONG (-1)

/* Verdict for each reference
   column. CLEAN means no row
   stores it NULL. WRONG is a
   view, a table missing a
   readable reference column
   (the table guard's verdict to
   name, reported here so doctor
   never reads it clean), or a
   row whose reference is NULL.
   MISSING is no object with the
   table's name. */
typedef struct {
    int members_room;
    int members_agent;
    int tasks_room;
    int tasks_agent;
    int messages_room;
    int messages_agent;
} tc_db_null_reference_guard;

/* Fill *out with the verdicts.
   *out is zeroed first, so on
   failure every column reads
   MISSING rather than stale
   data. A database missing the
   tables entirely reports all
   MISSING, not an error.
   Read-only. */
int tc_db_null_reference_guard_check(
        sqlite3 *db,
        tc_db_null_reference_guard *out);

/* Count of columns not CLEAN, or
   -1 when guard is NULL. Zero
   means every member, task and
   message names its room and
   agent, so JOIN listings and
   membership readings stay
   honest. */
long tc_db_null_reference_guard_problems(
        const tc_db_null_reference_guard *guard);

#endif
