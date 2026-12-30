/* db bidi-text guard module
   (db-62): read-only audit of the
   canonical TEXT columns for a
   stored bidi embedding, override
   or isolate control: U+202A to
   U+202E (LRE, RLE, PDF, LRO, RLO)
   and U+2066 to U+2069 (LRI, RLI,
   FSI, PDI). Every earlier text
   facet passes one: it is stored
   as text (db-48), is not ''
   (db-49), is valid UTF-8 (db-50),
   holds no NUL (db-51), no C0/DEL
   byte (db-52) and no C1 control
   (db-61), while unique, notnull,
   declaration, integrity, FK and
   orphan facets all pass. Yet a
   foreign writer can store
   'alice'||char(8238)||'ecila' as
   an agent name -- U+202E RLO
   reorders everything after it
   on screen, so the name a reader
   sees in the room, the log and
   the terminal is not the name
   stored, and no caller can type
   the stored spelling back for a
   lookup. That is the Trojan
   Source spoof, in stored text.
   Doctor called it healthy. This
   module reads each present TEXT
   value by byte length and refuses
   the exact three-byte UTF-8
   encodings E2 80 AA..AE and
   E2 81 A6..A9. It only reports;
   it never creates, deletes, or
   repairs. Caller owns the handle.
   Scope is present text values
   only: NULL is an absence for the
   notnull/default verdicts, a blob
   is db-48's, an invalid UTF-8
   sequence is db-50's (the refused
   triples are themselves valid
   UTF-8, so the two verdicts never
   share a value), C0/DEL is
   db-52's and C1 is db-61's. The
   neighbours stay clean on
   purpose: U+2028/U+2029 line and
   paragraph separators, U+202F
   narrow NBSP, U+2065 and U+206A
   under the same E2 81 lead, and
   the joiner/mark family --
   U+200C ZWNJ, U+200D ZWJ (Bangla
   conjuncts and emoji need it),
   U+200E/U+200F LRM/RLM for mixed
   Bangla/English lines -- are
   ordinary text here, not this
   verdict. Members has no TEXT
   column, and messages.reply_to
   is not read at all (NULL there
   is the legacy opener spelling
   db-13 pins healthy). */
#ifndef TC_DB_BIDI_TEXT_GUARD_DB62_H
#define TC_DB_BIDI_TEXT_GUARD_DB62_H
#include <sqlite3.h>

/* Return codes for
   tc_db_bidi_text_guard_check. */
#define TC_DB_BIDI_TEXT_GUARD_OK 0
#define TC_DB_BIDI_TEXT_GUARD_EINVAL (-1)
#define TC_DB_BIDI_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   c1-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a bidi
   control no reader should echo. */
#define TC_DB_BIDI_TEXT_CLEAN 1
#define TC_DB_BIDI_TEXT_MISSING 0
#define TC_DB_BIDI_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a bidi
   embedding/override/isolate
   control. WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding such a control
   in a TEXT column. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_bidi_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_bidi_text_guard_check(
        sqlite3 *db,
        tc_db_bidi_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   bidi control, so no stored name
   reorders itself on screen. */
long tc_db_bidi_text_guard_problems(
        const tc_db_bidi_text_guard *guard);

#endif
