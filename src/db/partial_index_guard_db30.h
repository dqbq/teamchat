/* db partial-index guard module (db-30):
   read-only unexpected-partial-index audit.
   db.c declares its three indexes plain --
   idx_messages_room ON messages(room_id,id),
   idx_tasks_room ON tasks(room_id,id),
   idx_members_agent ON members(agent_id) -- with
   no WHERE clause, so each index holds every row
   and the planner may use it for any room/agent
   lookup. No other guard looks at partiality:
   the index guard (db-01) reads name, unique
   and columns from PRAGMA index_list/index_info
   but never its partial column, and the
   extra-index guard (db-19) matches a named
   origin-'c' index by name alone, so a canonical
   index hand-recreated partial -- say
   idx_messages_room ... WHERE id>0 -- passes
   both, and every table facet besides, while
   rows outside the predicate are absent from
   the index and the planner silently falls back
   to full table scans for the general room
   listing. CREATE INDEX IF NOT EXISTS keeps
   such an index forever; nothing in the open
   path rewrites its predicate. SQLite exposes
   the fact directly as the partial column of
   PRAGMA index_list, so this module reads that
   flag for each canonical index on its own
   table: no stored-text scan, no predicate
   parsing. It only reports; it never creates,
   drops, or repairs. Caller owns the handle.
   Scope is the canonical three: a partial index
   under any other name is already counted by
   the extra-index guard, and constraint
   autoindexes cannot be partial at all. A
   non-partial canonical index reads CLEAN here
   even when unique or on wrong columns: those
   are the index guard's verdict, and naming
   them twice would double-count one fault. */
#ifndef TC_DB_PARTIAL_INDEX_GUARD_DB30_H
#define TC_DB_PARTIAL_INDEX_GUARD_DB30_H
#include <sqlite3.h>

/* Return codes for
   tc_db_partial_index_guard_check. */
#define TC_DB_PARTIAL_INDEX_GUARD_OK       0
#define TC_DB_PARTIAL_INDEX_GUARD_EINVAL  (-1)
#define TC_DB_PARTIAL_INDEX_GUARD_ESQLITE (-2)

/* Per-index verdicts. Like the without-rowid
   guard there is no PRESENT: the expected
   state is an absence, spelled CLEAN so an
   operator never reads "present" as good news
   about a predicate db.c never declared. */
#define TC_DB_PARTIAL_INDEX_CLEAN   1
#define TC_DB_PARTIAL_INDEX_MISSING 0
#define TC_DB_PARTIAL_INDEX_WRONG  (-1)

/* Verdict for each index db.c is responsible
   for creating. WRONG is a canonical index
   carrying a WHERE predicate (or one whose
   partial flag cannot be read, which cannot
   be proven predicate-free). MISSING is no
   index of that name on its own table -- an
   index of that name squatting on another
   table is not the index db.c intends.
   Canonical names match case-insensitively,
   as SQLite itself resolves them. */
typedef struct {
    int messages_room;
    int tasks_room;
    int members_agent;
} tc_db_partial_index_guard;

/* Fill *out with the verdicts. *out is zeroed
   first, so on failure every index reads
   MISSING rather than stale data. A database
   missing the tables entirely reports all
   MISSING, not an error. Read-only. */
int tc_db_partial_index_guard_check(
        sqlite3 *db, tc_db_partial_index_guard *out);

/* Count of indexes not CLEAN, or -1 when guard
   is NULL. Zero means no canonical index is
   partial. */
long tc_db_partial_index_guard_problems(
        const tc_db_partial_index_guard *guard);

#endif
