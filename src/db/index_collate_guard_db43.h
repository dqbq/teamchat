/* db index-collate guard module
   (db-43): read-only unexpected-
   index-COLLATE audit. db.c declares
   its three indexes plain --
   idx_messages_room ON
   messages(room_id,id),
   idx_tasks_room ON tasks(room_id,id),
   idx_members_agent ON
   members(agent_id) -- with no
   COLLATE clause, so every key
   compares BINARY, the comparison
   the room/agent listings rely on.
   No other guard looks at key
   collation: the index guard (db-01)
   reads name, unique and columns
   from PRAGMA index_list/index_info,
   neither of which reports
   collation, the extra-index guard
   (db-19) matches a named origin-'c'
   index by name alone, the
   partial-index guard (db-30) reads
   only the partial flag, the
   DESC-index guard (db-32) reads
   only the desc flag, and the
   collate guard (db-28) scans the
   stored CREATE TABLE text, which
   an index-level COLLATE never
   enters. So a canonical index
   hand-recreated with a COLLATE
   key -- say idx_messages_room ON
   messages(room_id COLLATE NOCASE,
   id) -- passes all of them, and
   every table facet besides, while
   its keys compare under a sequence
   db.c never declared: text that
   slips past the INTEGER affinity
   of room_id/agent_id (a non-numeric
   string is stored as text) then
   orders and matches
   case-insensitively in the index
   instead of bytewise. CREATE INDEX
   IF NOT EXISTS keeps such an index
   forever; nothing in the open path
   rewrites its collation. SQLite
   exposes the fact directly as the
   coll column of PRAGMA
   index_xinfo, so this module reads
   that column for every key column
   of each canonical index on its
   own table: no stored-text scan,
   no clause parsing. It only
   reports; it never creates, drops,
   or repairs. Caller owns the
   handle. Scope is the canonical
   three: a COLLATE index under any
   other name is already counted by
   the extra-index guard, and
   constraint autoindexes take their
   collation from the table
   declaration the collate guard
   already scans. A BINARY canonical
   index reads CLEAN here even when
   unique, partial, DESC or on wrong
   columns: those are the index,
   partial and DESC guards'
   verdicts, and naming them twice
   would double-count one fault. */
#ifndef TC_DB_INDEX_COLLATE_GUARD_DB43_H
#define TC_DB_INDEX_COLLATE_GUARD_DB43_H
#include <sqlite3.h>

/* Return codes for
   tc_db_index_collate_guard_check. */
#define TC_DB_INDEX_COLLATE_GUARD_OK       0
#define TC_DB_INDEX_COLLATE_GUARD_EINVAL  (-1)
#define TC_DB_INDEX_COLLATE_GUARD_ESQLITE (-2)

/* Per-index verdicts. Like the
   DESC-index guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about a collation db.c
   never declared. */
#define TC_DB_INDEX_COLLATE_CLEAN   1
#define TC_DB_INDEX_COLLATE_MISSING 0
#define TC_DB_INDEX_COLLATE_WRONG  (-1)

/* Verdict for each index db.c is
   responsible for creating. WRONG
   is a canonical index carrying a
   non-BINARY key collation (or one
   whose key collation cannot be
   read, which cannot be proven
   BINARY). MISSING is no index of
   that name on its own table -- an
   index of that name squatting on
   another table is not the index
   db.c intends. Canonical names
   match case-insensitively, as
   SQLite itself resolves them, and
   so does the BINARY spelling. */
typedef struct {
    int messages_room;
    int tasks_room;
    int members_agent;
} tc_db_index_collate_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every index reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_index_collate_guard_check(
        sqlite3 *db,
        tc_db_index_collate_guard *out);

/* Count of indexes not CLEAN, or -1
   when guard is NULL. Zero means
   every canonical index key
   compares BINARY. */
long tc_db_index_collate_guard_problems(
        const tc_db_index_collate_guard *guard);

#endif
