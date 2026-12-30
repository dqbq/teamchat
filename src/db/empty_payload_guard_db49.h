/* db empty-payload guard module
   (db-49): read-only audit of the
   four payload columns every write
   edge refuses empty -- agents.name
   and rooms.name (the facade's
   bad_name and the HTTP endpoint's
   empty room/agent refusal),
   tasks.task (bad_name in
   tc_assign_task/tc_task_add) and
   messages.body (bad_name in
   tc_message_post, empty body over
   HTTP). An empty string satisfies
   every declaration guard: it is
   not NULL (notnull guard), it is
   a distinct UNIQUE value (unique
   guard), it is stored as text
   (text-storage guard db-48), and
   ids/references around it stay
   exact, so integrity, FK and
   orphan facets pass while doctor
   calls the database healthy. Yet
   an agent or room named '' is
   unreachable -- every name lookup
   refuses an empty name before it
   queries -- and an empty task or
   body renders as a blank row no
   reader can act on. SQLite
   exposes the fact directly:
   col='' per canonical table, no
   stored-text scan. It only
   reports; it never creates,
   deletes, or repairs. Caller owns
   the handle. Scope is exactly
   those four columns: role/topic
   may legitimately be '' (the
   facade stores '' for a NULL
   role/topic), status/created are
   defaulted columns whose values
   stay with their own verdicts,
   NULL is an absence for the
   notnull/default guards (NULL=''
   is never true, so it is clean
   here), a blob is db-48's verdict
   (x''='' is false), and a
   whitespace-only value is not
   empty -- bad_name accepts it,
   so this guard does too. Members
   has no payload column. */
#ifndef TC_DB_EMPTY_PAYLOAD_GUARD_DB49_H
#define TC_DB_EMPTY_PAYLOAD_GUARD_DB49_H
#include <sqlite3.h>

/* Return codes for
   tc_db_empty_payload_guard_check. */
#define TC_DB_EMPTY_PAYLOAD_GUARD_OK 0
#define TC_DB_EMPTY_PAYLOAD_GUARD_EINVAL (-1)
#define TC_DB_EMPTY_PAYLOAD_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   text-storage guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about an empty
   payload no write edge admits. */
#define TC_DB_EMPTY_PAYLOAD_CLEAN 1
#define TC_DB_EMPTY_PAYLOAD_MISSING 0
#define TC_DB_EMPTY_PAYLOAD_WRONG (-1)

/* Verdict for each canonical table
   carrying a payload column. CLEAN
   means no row holds '' in that
   table's payload column. WRONG is
   a view, a table missing a
   readable payload column (the
   table guard's verdict to name,
   reported here so doctor never
   reads it clean), or a row with
   an empty payload. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_empty_payload_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_empty_payload_guard_check(
        sqlite3 *db,
        tc_db_empty_payload_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   every payload is non-empty, as
   every write edge requires. */
long tc_db_empty_payload_guard_problems(
        const tc_db_empty_payload_guard *guard);

#endif
