/* db extra-default guard module
   (db-46): read-only unexpected-
   DEFAULT audit. db.c declares a
   DEFAULT on exactly six columns:
   created on agents/rooms/tasks/
   messages (CURRENT_TIMESTAMP),
   tasks.status ('assigned') and
   messages.reply_to (0, the
   migration column) -- the default
   guard's (db-04) six. Every other
   canonical column -- the ids,
   agents/rooms name, agents.role,
   rooms.topic, members.room_id/
   agent_id, the tasks/messages
   room/agent references, tasks.task
   and messages.body -- is declared
   with no default, so PRAGMA
   table_info reports dflt_value
   NULL for all sixteen of them on
   any database db.c creates. No
   other guard reads that field on
   those columns: the table guard
   (db-01) reads column name/type/pk
   slot from table_info and never
   its dflt_value, the default guard
   checks presence on its six
   declared columns only, and the
   notnull/unique guards read the
   notnull flag. So a table hand-
   recreated with a DEFAULT db.c
   never declared -- members.room_id
   INTEGER DEFAULT 1 REFERENCES
   rooms(id), or messages.body TEXT
   NOT NULL DEFAULT '' -- passes all
   of them while its schema silently
   invents values: a write omitting
   the column stores the invented
   room or empty body instead of
   the NULL or constraint error the
   declared schema gives, and
   CREATE TABLE IF NOT EXISTS keeps
   the altered table forever; nothing
   in the open path strips it. An
   explicit DEFAULT NULL is also a
   declaration db.c never made and
   reads WRONG: dflt_value reports
   the text NULL, not SQL NULL.
   SQLite exposes the fact directly:
   PRAGMA table_info reports
   dflt_value per column, so this
   module reads that field for the
   sixteen expected-default-free
   columns: no stored-text scan for
   the verdict itself. It only
   reports; it never creates, drops,
   or repairs. Caller owns the
   handle. The six declared-default
   columns are not judged here even
   when their default differs: that
   is the default guard's verdict,
   and naming it twice would double-
   count one fault. */
#ifndef TC_DB_EXTRA_DEFAULT_GUARD_DB46_H
#define TC_DB_EXTRA_DEFAULT_GUARD_DB46_H
#include <sqlite3.h>

/* Return codes for
   tc_db_extra_default_guard_check. */
#define TC_DB_EXTRA_DEFAULT_GUARD_OK       0
#define TC_DB_EXTRA_DEFAULT_GUARD_EINVAL  (-1)
#define TC_DB_EXTRA_DEFAULT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   extra-notnull guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about a DEFAULT db.c
   never declared. */
#define TC_DB_EXTRA_DEFAULT_CLEAN   1
#define TC_DB_EXTRA_DEFAULT_MISSING 0
#define TC_DB_EXTRA_DEFAULT_WRONG  (-1)

/* Verdict for each canonical table
   db.c declares. CLEAN means every
   expected-default-free column of
   the table reports dflt_value
   NULL. WRONG is a view, an
   expected-default-free column
   absent (the table guard's verdict
   to name, reported here so doctor
   never reads it clean), or one
   carrying a DEFAULT. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_extra_default_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_extra_default_guard_check(
        sqlite3 *db,
        tc_db_extra_default_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means no
   canonical column carries a
   DEFAULT db.c never declared. */
long tc_db_extra_default_guard_problems(
        const tc_db_extra_default_guard *guard);

#endif
