/* db index-include guard module
   (db-44): read-only unexpected-
   index-INCLUDE audit. db.c declares
   its three indexes plain --
   idx_messages_room ON
   messages(room_id,id),
   idx_tasks_room ON tasks(room_id,id),
   idx_members_agent ON
   members(agent_id) -- with no
   INCLUDE clause, so each index
   stores only its key columns plus
   the rowid. No other guard looks
   at included payload columns: the
   index guard (db-01) reads name,
   unique and key columns from
   PRAGMA index_list/index_info,
   and index_info lists key columns
   only, the extra-index guard
   (db-19) matches a named origin-'c'
   index by name alone, the
   partial-index guard (db-30) reads
   only the partial flag, the
   DESC-index guard (db-32) and the
   index-collate guard (db-43) read
   only key rows of index_xinfo and
   skip non-key rows outright. So a
   canonical index hand-recreated
   with an INCLUDE payload -- say
   idx_messages_room ON
   messages(room_id,id)
   INCLUDE(body) -- passes all of
   them, and every table facet
   besides, while every message
   body is duplicated into the
   index db.c declared key-only:
   the file grows a second copy of
   the payload, every insert and
   body update maintains it, and
   nothing names why. CREATE INDEX
   IF NOT EXISTS keeps such an
   index forever; nothing in the
   open path rewrites it. SQLite
   exposes the fact directly:
   PRAGMA index_xinfo lists an
   included column as a non-key row
   (key=0) carrying a real column
   id, distinct from the rowid row
   (cid=-1) every rowid-table index
   carries, so this module reads
   that distinction for each
   canonical index on its own
   table: no stored-text scan, no
   clause parsing. It only reports;
   it never creates, drops, or
   repairs. Caller owns the handle.
   Scope is the canonical three: an
   INCLUDE index under any other
   name is already counted by the
   extra-index guard, and
   constraint autoindexes cannot
   carry INCLUDE. A payload-free
   canonical index reads CLEAN here
   even when unique, partial, DESC,
   COLLATE-keyed or on wrong
   columns: those are the index,
   partial, DESC and index-collate
   guards' verdicts, and naming
   them twice would double-count
   one fault. */
#ifndef TC_DB_INDEX_INCLUDE_GUARD_DB44_H
#define TC_DB_INDEX_INCLUDE_GUARD_DB44_H
#include <sqlite3.h>

/* Return codes for
   tc_db_index_include_guard_check. */
#define TC_DB_INDEX_INCLUDE_GUARD_OK       0
#define TC_DB_INDEX_INCLUDE_GUARD_EINVAL  (-1)
#define TC_DB_INDEX_INCLUDE_GUARD_ESQLITE (-2)

/* Per-index verdicts. Like the
   index-collate guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about a payload db.c
   never declared. */
#define TC_DB_INDEX_INCLUDE_CLEAN   1
#define TC_DB_INDEX_INCLUDE_MISSING 0
#define TC_DB_INDEX_INCLUDE_WRONG  (-1)

/* Verdict for each index db.c is
   responsible for creating. WRONG
   is a canonical index carrying an
   included payload column (or one
   whose rows cannot be read, which
   cannot be proven payload-free).
   MISSING is no index of that name
   on its own table -- an index of
   that name squatting on another
   table is not the index db.c
   intends. Canonical names match
   case-insensitively, as SQLite
   itself resolves them. */
typedef struct {
    int messages_room;
    int tasks_room;
    int members_agent;
} tc_db_index_include_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every index reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_index_include_guard_check(
        sqlite3 *db,
        tc_db_index_include_guard *out);

/* Count of indexes not CLEAN, or -1
   when guard is NULL. Zero means
   no canonical index carries an
   included payload column. */
long tc_db_index_include_guard_problems(
        const tc_db_index_include_guard *guard);

#endif
