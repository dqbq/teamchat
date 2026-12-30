/* db null-default guard module
   (db-59): read-only audit of
   the two defaulted columns
   db-58 did not scope --
   tasks.status (DEFAULT
   'assigned') and
   messages.reply_to (DEFAULT 0)
   -- for a stored NULL. db.c
   stamps both only by their
   defaults and no write edge
   sets either to NULL, so a row
   teamchat itself writes always
   carries a status word and a
   reply id (0 = not a reply).
   But both columns are declared
   nullable (extra-notnull db-45
   refuses tightening them) and
   an explicit NULL beats a
   DEFAULT: a foreign writer can
   store status=NULL or
   reply_to=NULL and every facet
   before this one passes -- the
   default guard reads only the
   declared dflt_value, the
   notnull guard scopes role,
   topic, task and body, task
   status db-54 skips a NULL
   deferring to verdicts that
   never read the stored value,
   the reply facets compare
   COALESCE(reply_to,0) or
   reply_to </> a bound a NULL
   never satisfies, and text
   storage db-48 allows typeof
   null, while integrity, FK,
   orphan, unique and table
   facets pass. Doctor calls the
   database healthy while
   readers COALESCE the status
   to 'assigned' and reply_to to
   0, so a task with no state
   reads assigned and a reply
   with no parent reads as a
   top-level post. This module
   counts status IS NULL and
   reply_to IS NULL and refuses
   any. It only reports; it
   never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is the stored
   NULL alone: a status word
   outside the vocabulary is
   db-54's verdict, a dangling/
   self/negative/future reply
   is the orphan audit's, a
   blob/integer/real status is
   db-48's storage-class
   verdict, and created NULL is
   db-58's, so all are skipped
   here. */
#ifndef TC_DB_NULL_DEFAULT_GUARD_DB59_H
#define TC_DB_NULL_DEFAULT_GUARD_DB59_H
#include <sqlite3.h>

/* Return codes for
   tc_db_null_default_guard_check. */
#define TC_DB_NULL_DEFAULT_GUARD_OK 0
#define TC_DB_NULL_DEFAULT_GUARD_EINVAL (-1)
#define TC_DB_NULL_DEFAULT_GUARD_ESQLITE (-2)

/* Per-column verdicts. Like the
   null-created guard there is
   no PRESENT: the expected
   state is an absence, spelled
   CLEAN so an operator never
   reads "present" as good news
   about a row with no state. */
#define TC_DB_NULL_DEFAULT_CLEAN 1
#define TC_DB_NULL_DEFAULT_MISSING 0
#define TC_DB_NULL_DEFAULT_WRONG (-1)

/* Verdict for each defaulted
   column. CLEAN means no row
   stores it NULL. WRONG is a
   view, a table missing a
   readable column (the table
   guard's verdict to name,
   reported here so doctor
   never reads it clean), or a
   row whose column is NULL.
   MISSING is no object with
   the table's name. */
typedef struct {
    int tasks_status;
    int messages_reply_to;
} tc_db_null_default_guard;

/* Fill *out with the verdicts.
   *out is zeroed first, so on
   failure every column reads
   MISSING rather than stale
   data. A database missing the
   tables entirely reports all
   MISSING, not an error.
   Read-only. */
int tc_db_null_default_guard_check(
        sqlite3 *db,
        tc_db_null_default_guard *out);

/* Count of columns not CLEAN,
   or -1 when guard is NULL.
   Zero means every task carries
   a status and every message a
   reply id, so state and reply
   readings stay honest. */
long tc_db_null_default_guard_problems(
        const tc_db_null_default_guard *guard);

#endif
