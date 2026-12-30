/* db INCLUDE-index guard module (db-33):
   read-only unexpected-INCLUDE-column audit.
   db.c declares its three indexes key-only
   -- idx_messages_room ON messages(room_id,id),
   idx_tasks_room ON tasks(room_id,id),
   idx_members_agent ON members(agent_id) -- so
   each index stores only its key columns plus
   the rowid. No other guard looks at included
   columns: the index guard (db-01) reads name,
   unique and key column names from PRAGMA
   index_list/index_info, and index_info lists
   key columns only, the extra-index guard
   (db-19) matches a named origin-'c' index by
   name alone, the partial-index guard (db-30)
   reads only the partial flag, and the
   DESC-index guard (db-32) reads the desc flag
   on key rows and skips non-key rows, so a
   canonical index hand-recreated with an
   INCLUDE clause -- say idx_messages_room ON
   messages(room_id,id) INCLUDE(body) -- passes
   all four, and every table facet besides,
   while every index entry silently duplicates
   the payload column, bloating the index and
   every write that maintains it. CREATE INDEX
   IF NOT EXISTS keeps such an index forever;
   nothing in the open path strips its payload.
   SQLite exposes the fact directly in PRAGMA
   index_xinfo: an included column is a non-key
   row (key=0) with a real column id (cid>=0),
   while the rowid tail every index carries is
   cid=-1, so this module reads that pair for
   each canonical index on its own table: no
   stored-text scan, no INCLUDE parsing. It
   only reports; it never creates, drops, or
   repairs. Caller owns the handle. Scope is
   the canonical three: an INCLUDE index under
   any other name is already counted by the
   extra-index guard, and constraint
   autoindexes are not db.c's to declare. A
   key-only canonical index reads CLEAN here
   even when unique, partial, DESC or on wrong
   columns: those are the index, partial and
   DESC guards' verdicts, and naming them twice
   would double-count one fault. */
#ifndef TC_DB_INCLUDE_INDEX_GUARD_DB33_H
#define TC_DB_INCLUDE_INDEX_GUARD_DB33_H
#include <sqlite3.h>

/* Return codes for
   tc_db_include_index_guard_check. */
#define TC_DB_INCLUDE_INDEX_GUARD_OK       0
#define TC_DB_INCLUDE_INDEX_GUARD_EINVAL  (-1)
#define TC_DB_INCLUDE_INDEX_GUARD_ESQLITE (-2)

/* Per-index verdicts. Like the partial- and
   DESC-index guards there is no PRESENT: the
   expected state is an absence, spelled CLEAN
   so an operator never reads "present" as
   good news about a payload db.c never
   declared. */
#define TC_DB_INCLUDE_INDEX_CLEAN   1
#define TC_DB_INCLUDE_INDEX_MISSING 0
#define TC_DB_INCLUDE_INDEX_WRONG  (-1)

/* Verdict for each index db.c is responsible
   for creating. WRONG is a canonical index
   carrying an INCLUDE column (or one whose
   columns cannot be read, which cannot be
   proven key-only). MISSING is no index of
   that name on its own table -- an index of
   that name squatting on another table is not
   the index db.c intends. Canonical names
   match case-insensitively, as SQLite itself
   resolves them. */
typedef struct {
    int messages_room;
    int tasks_room;
    int members_agent;
} tc_db_include_index_guard;

/* Fill *out with the verdicts. *out is zeroed
   first, so on failure every index reads
   MISSING rather than stale data. A database
   missing the tables entirely reports all
   MISSING, not an error. Read-only. */
int tc_db_include_index_guard_check(
        sqlite3 *db, tc_db_include_index_guard *out);

/* Count of indexes not CLEAN, or -1 when guard
   is NULL. Zero means no canonical index has
   an INCLUDE column. */
long tc_db_include_index_guard_problems(
        const tc_db_include_index_guard *guard);

#endif
