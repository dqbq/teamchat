/* db future-created guard module
   (db-55): read-only audit of the
   four created columns -- agents,
   rooms, tasks, messages. db.c
   declares each TEXT DEFAULT
   CURRENT_TIMESTAMP and no write
   edge ever sets one, so every
   stamp teamchat stores is the
   SQLite UTC clock at insert time:
   it can equal the doctor run's
   clock, never lead it. But the
   tables are not STRICT and
   created carries no CHECK: a
   foreign writer can store
   '9999-12-31 23:59:59', and that
   stamp is calendar-real in the
   exact stored shape (db-53
   clean), stored as text (db-48
   clean), not '' (db-49 clean),
   valid UTF-8 (db-50 clean),
   NUL-free (db-51 clean) and
   control-free (db-52 clean),
   while unique, notnull,
   declaration, integrity, FK and
   orphan facets all pass. Doctor
   calls the database healthy
   while readers emit a wire time
   millennia ahead, created text
   ordering puts the row after
   every real row forever, and
   last-active ages go negative.
   This module reads each present
   TEXT created value by byte
   length and refuses any stamp
   in the exact stored shape that
   is strictly after the audit
   clock (CURRENT_TIMESTAMP, the
   same UTC form the default
   stamps, so byte order is time
   order). It only reports; it
   never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is shape-valid
   present text only: a malformed
   stamp is db-53's verdict, NULL
   is an absence for the
   notnull/default verdicts and a
   blob/integer/real is db-48's
   storage-class verdict, so all
   are clean here. Members has no
   created column. */
#ifndef TC_DB_FUTURE_CREATED_GUARD_DB55_H
#define TC_DB_FUTURE_CREATED_GUARD_DB55_H
#include <sqlite3.h>

/* Return codes for
   tc_db_future_created_guard_check. */
#define TC_DB_FUTURE_CREATED_GUARD_OK 0
#define TC_DB_FUTURE_CREATED_GUARD_EINVAL (-1)
#define TC_DB_FUTURE_CREATED_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   created-stamp guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so
   an operator never reads
   "present" as good news about
   a stamp from the future. */
#define TC_DB_FUTURE_CREATED_CLEAN 1
#define TC_DB_FUTURE_CREATED_MISSING 0
#define TC_DB_FUTURE_CREATED_WRONG (-1)

/* Verdict for each canonical table
   carrying a created column.
   CLEAN means no present text
   created value in the stored
   shape is after the audit clock.
   WRONG is a view, a table
   missing a readable created
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it
   clean), or a row stamped ahead
   of the clock. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_future_created_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_future_created_guard_check(
        sqlite3 *db,
        tc_db_future_created_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no stored stamp leads the
   clock, so created ordering and
   wire times stay honest. */
long tc_db_future_created_guard_problems(
        const tc_db_future_created_guard *guard);

#endif
