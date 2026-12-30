/* db created-stamp guard module
   (db-53): read-only audit of the
   four created columns -- agents,
   rooms, tasks, messages. db.c
   declares each TEXT DEFAULT
   CURRENT_TIMESTAMP and no write
   edge ever sets one, so every
   stamp teamchat stores is the
   SQLite UTC form
   "YYYY-MM-DD HH:MM:SS", the exact
   shape the message-time reader
   accepts before it will emit a
   wire time. But the tables are
   not STRICT and created carries
   no CHECK: a foreign writer can
   store '2026-02-29 12:00:00' (no
   such day), '2026-01-01T00:00:00Z'
   or 'not-a-time' outright, and
   typeof still reports 'text'
   (db-48 clean), it is not ''
   (db-49 clean), it is valid
   UTF-8 (db-50 clean), holds no
   NUL (db-51 clean) and no C0/DEL
   control (db-52 clean), while
   unique, notnull, declaration,
   integrity, FK and orphan facets
   all pass. Doctor calls the
   database healthy while every
   reader that parses the stamp
   rejects or omits the row and
   text ordering of created stops
   meaning time ordering. This
   module reads each present TEXT
   created value by byte length
   and refuses any that is not a
   calendar-real stamp in the exact
   stored shape: real month
   lengths, leap years honoured,
   hour 0-23, minute/second 0-59,
   year at least 1. It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is
   present text values only: NULL
   is an absence for the
   notnull/default verdicts and a
   blob/integer/real is db-48's
   storage-class verdict, so both
   are clean here. Members has no
   created column. */
#ifndef TC_DB_CREATED_STAMP_GUARD_DB53_H
#define TC_DB_CREATED_STAMP_GUARD_DB53_H
#include <sqlite3.h>

/* Return codes for
   tc_db_created_stamp_guard_check. */
#define TC_DB_CREATED_STAMP_GUARD_OK 0
#define TC_DB_CREATED_STAMP_GUARD_EINVAL (-1)
#define TC_DB_CREATED_STAMP_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   control-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so
   an operator never reads
   "present" as good news about
   a stamp no reader can parse. */
#define TC_DB_CREATED_STAMP_CLEAN 1
#define TC_DB_CREATED_STAMP_MISSING 0
#define TC_DB_CREATED_STAMP_WRONG (-1)

/* Verdict for each canonical table
   carrying a created column.
   CLEAN means every present text
   created value is a calendar-real
   "YYYY-MM-DD HH:MM:SS" stamp.
   WRONG is a view, a table
   missing a readable created
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it
   clean), or a row whose created
   text is not such a stamp.
   MISSING is no object with
   that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_created_stamp_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_created_stamp_guard_check(
        sqlite3 *db,
        tc_db_created_stamp_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   every present created stamp
   parses as the stored UTC form,
   so no reader rejects a row for
   its stamp alone. */
long tc_db_created_stamp_guard_problems(
        const tc_db_created_stamp_guard *guard);

#endif
