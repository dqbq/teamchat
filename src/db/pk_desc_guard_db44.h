/* db pk-desc guard module
   (db-44): read-only unexpected-
   primary-key-DESC audit. db.c
   declares members with a plain
   ascending composite key --
   PRIMARY KEY(room_id,agent_id) --
   so the pk autoindex SQLite mints
   for it stores (room_id,agent_id)
   ascending, the order room
   membership listings read. No
   other guard looks at that
   autoindex's key direction: the
   DESC-index guard (db-32) scopes
   only the three named indexes and
   explicitly leaves constraint
   autoindexes alone, the unique
   guard (db-03) reads the desc
   flag only on the agents/rooms
   name autoindex, the extra-index
   guard (db-19) consumes the
   members pk autoindex by origin
   plus key column names and never
   reads direction, and the table
   guard (db-01) reads column
   name/type/pk slot from
   table_info, which reports the
   same slots either way. So a
   members table hand-recreated
   with PRIMARY KEY(room_id DESC,
   agent_id) passes all of them,
   and every other facet besides
   (no COLLATE, CHECK, conflict or
   generated clause for the text
   guards to scan), while its key
   stores descending under a
   declaration db.c never made.
   CREATE TABLE IF NOT EXISTS keeps
   such a table forever; nothing in
   the open path rewrites its key
   direction. SQLite exposes the
   fact directly: PRAGMA
   index_list(members) marks the
   primary-key autoindex with
   origin 'pk', and PRAGMA
   index_xinfo reports the desc
   flag per key column, so this
   module reads that flag for the
   pk autoindex: no stored-text
   scan, no clause parsing. It only
   reports; it never creates, drops,
   or repairs. Caller owns the
   handle. Scope is the members
   primary key, the one composite
   key db.c declares: the other
   tables' INTEGER PRIMARY KEY is
   the rowid alias and mints no
   autoindex (a DESC spelling there
   mints one the extra-index guard
   already counts), and the
   agents/rooms name autoindex
   direction is the unique guard's
   verdict. An ascending members pk
   reads CLEAN here even on wrong
   columns or with a COLLATE key:
   those are the table, extra-index
   and collate guards' verdicts,
   and naming them twice would
   double-count one fault. */
#ifndef TC_DB_PK_DESC_GUARD_DB44_H
#define TC_DB_PK_DESC_GUARD_DB44_H
#include <sqlite3.h>

/* Return codes for
   tc_db_pk_desc_guard_check. */
#define TC_DB_PK_DESC_GUARD_OK       0
#define TC_DB_PK_DESC_GUARD_EINVAL  (-1)
#define TC_DB_PK_DESC_GUARD_ESQLITE (-2)

/* Per-key verdicts. Like the
   DESC-index guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about a direction db.c
   never declared. */
#define TC_DB_PK_DESC_CLEAN   1
#define TC_DB_PK_DESC_MISSING 0
#define TC_DB_PK_DESC_WRONG  (-1)

/* Verdict for the members primary
   key db.c is responsible for
   declaring. WRONG is a pk
   autoindex carrying a DESC key
   column (or one whose direction
   cannot be read, which cannot be
   proven ascending). MISSING is no
   members table, or a members table
   with no primary-key autoindex at
   all -- the table guard's verdict
   to name, reported here so doctor
   never reads it clean. */
typedef struct {
    int members;
} tc_db_pk_desc_guard;

/* Fill *out with the verdict. *out
   is zeroed first, so on failure
   the key reads MISSING rather than
   stale data. A database missing
   the table entirely reports
   MISSING, not an error. Read-only. */
int tc_db_pk_desc_guard_check(
        sqlite3 *db,
        tc_db_pk_desc_guard *out);

/* 1 when the members primary key is
   not CLEAN, 0 when it is, or -1
   when guard is NULL. Zero means
   the pk autoindex stores its keys
   ascending as db.c declares. */
long tc_db_pk_desc_guard_problems(
        const tc_db_pk_desc_guard *guard);

#endif
