/* db DESC-index guard module (db-32):
   read-only unexpected-DESC-key audit.
   db.c declares its three indexes ascending
   -- idx_messages_room ON messages(room_id,id),
   idx_tasks_room ON tasks(room_id,id),
   idx_members_agent ON members(agent_id) -- so
   each index stores its keys in the order the
   room/agent listings read them. No other guard
   looks at key direction: the index guard
   (db-01) reads name, unique and column names
   from PRAGMA index_list/index_info, neither of
   which reports direction, the extra-index
   guard (db-19) matches a named origin-'c'
   index by name alone, and the partial-index
   guard (db-30) reads only the partial flag,
   so a canonical index hand-recreated with a
   DESC key -- say idx_messages_room ON
   messages(room_id,id DESC) -- passes all
   three, and every table facet besides, while
   the stored key order no longer matches the
   declared ascending order the listings rely
   on. CREATE INDEX IF NOT EXISTS keeps such an
   index forever; nothing in the open path
   rewrites its direction. SQLite exposes the
   fact directly as the desc column of PRAGMA
   index_xinfo, so this module reads that flag
   for every key column of each canonical index
   on its own table: no stored-text scan, no
   direction parsing. It only reports; it never
   creates, drops, or repairs. Caller owns the
   handle. Scope is the canonical three: a DESC
   index under any other name is already counted
   by the extra-index guard, and constraint
   autoindexes are not db.c's to declare. An
   ascending canonical index reads CLEAN here
   even when unique, partial or on wrong
   columns: those are the index and partial
   guards' verdicts, and naming them twice
   would double-count one fault. */
#ifndef TC_DB_DESC_INDEX_GUARD_DB32_H
#define TC_DB_DESC_INDEX_GUARD_DB32_H
#include <sqlite3.h>

/* Return codes for
   tc_db_desc_index_guard_check. */
#define TC_DB_DESC_INDEX_GUARD_OK       0
#define TC_DB_DESC_INDEX_GUARD_EINVAL  (-1)
#define TC_DB_DESC_INDEX_GUARD_ESQLITE (-2)

/* Per-index verdicts. Like the partial-index
   guard there is no PRESENT: the expected
   state is an absence, spelled CLEAN so an
   operator never reads "present" as good news
   about a direction db.c never declared. */
#define TC_DB_DESC_INDEX_CLEAN   1
#define TC_DB_DESC_INDEX_MISSING 0
#define TC_DB_DESC_INDEX_WRONG  (-1)

/* Verdict for each index db.c is responsible
   for creating. WRONG is a canonical index
   carrying a DESC key column (or one whose
   key direction cannot be read, which cannot
   be proven ascending). MISSING is no index
   of that name on its own table -- an index
   of that name squatting on another table is
   not the index db.c intends. Canonical names
   match case-insensitively, as SQLite itself
   resolves them. */
typedef struct {
    int messages_room;
    int tasks_room;
    int members_agent;
} tc_db_desc_index_guard;

/* Fill *out with the verdicts. *out is zeroed
   first, so on failure every index reads
   MISSING rather than stale data. A database
   missing the tables entirely reports all
   MISSING, not an error. Read-only. */
int tc_db_desc_index_guard_check(
        sqlite3 *db, tc_db_desc_index_guard *out);

/* Count of indexes not CLEAN, or -1 when guard
   is NULL. Zero means no canonical index has
   a DESC key. */
long tc_db_desc_index_guard_problems(
        const tc_db_desc_index_guard *guard);

#endif
