/* db extra-notnull guard module
   (db-45): read-only unexpected-
   NOT-NULL audit. db.c declares
   NOT NULL on exactly six columns:
   agents/rooms name (the unique
   guard's identity pair) and
   agents.role, rooms.topic,
   tasks.task, messages.body (the
   notnull guard's payload four).
   Every other canonical column --
   the ids, the created stamps,
   members.room_id/agent_id, the
   tasks/messages room/agent
   references, tasks.status and
   messages.reply_to -- is declared
   nullable, so PRAGMA table_info
   reports notnull=0 for all sixteen
   of them on any database db.c
   creates. No other guard reads
   that flag on those columns: the
   table guard (db-01) reads column
   name/type/pk slot from table_info
   and never its notnull column, the
   notnull guard (db-05) checks
   presence on its four payload
   columns only and deliberately
   scopes nothing else, and the
   unique guard (db-03) reads the
   name columns' pair. So a table
   hand-recreated with an extra
   NOT NULL db.c never declared --
   members.room_id INTEGER NOT NULL
   REFERENCES rooms(id), or
   messages.reply_to INTEGER NOT
   NULL DEFAULT 0 -- passes all of
   them while its schema silently
   tightens: writes the declared
   schema admits (a NULL reference,
   a NULL reply_to) start failing,
   and CREATE TABLE IF NOT EXISTS
   keeps the tightened table
   forever; nothing in the open path
   relaxes it. SQLite exposes the
   fact directly: PRAGMA table_info
   reports the notnull flag per
   column, so this module reads that
   flag for the sixteen expected-
   nullable columns: no stored-text
   scan for the verdict itself. It
   only reports; it never creates,
   drops, or repairs. Caller owns
   the handle. The six declared
   NOT NULL columns are not judged
   here even when nullable: that is
   the unique/notnull guards'
   verdict, and naming it twice
   would double-count one fault. A
   WITHOUT ROWID table reads CLEAN
   here: SQLite implicitly marks its
   primary-key columns NOT NULL, so
   the flag is the without-rowid
   guard's (db-29) fault to name,
   not an extra declaration. */
#ifndef TC_DB_EXTRA_NOTNULL_GUARD_DB45_H
#define TC_DB_EXTRA_NOTNULL_GUARD_DB45_H
#include <sqlite3.h>

/* Return codes for
   tc_db_extra_notnull_guard_check. */
#define TC_DB_EXTRA_NOTNULL_GUARD_OK       0
#define TC_DB_EXTRA_NOTNULL_GUARD_EINVAL  (-1)
#define TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   trigger guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about a constraint db.c
   never declared. */
#define TC_DB_EXTRA_NOTNULL_CLEAN   1
#define TC_DB_EXTRA_NOTNULL_MISSING 0
#define TC_DB_EXTRA_NOTNULL_WRONG  (-1)

/* Verdict for each canonical table
   db.c declares. CLEAN means every
   expected-nullable column of the
   table reports notnull=0 (or the
   table is WITHOUT ROWID, db-29's
   verdict). WRONG is a view, an
   expected-nullable column absent
   (the table guard's verdict to
   name, reported here so doctor
   never reads it clean), or one
   carrying NOT NULL. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_extra_notnull_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_extra_notnull_guard_check(
        sqlite3 *db,
        tc_db_extra_notnull_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means no
   canonical column carries a NOT
   NULL db.c never declared. */
long tc_db_extra_notnull_guard_problems(
        const tc_db_extra_notnull_guard *guard);

#endif
