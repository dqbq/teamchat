/* db application-id guard module (db-35):
   read-only foreign-application-id audit.
   db.c never sets PRAGMA application_id, so
   a database it creates keeps SQLite's
   default 0. That header field is SQLite's
   application-identity stamp: an application
   that owns a file format stamps its own
   nonzero id there so tools can tell whose
   file it is. No other guard looks at it:
   the pragma guard (db-01) reads the four
   per-connection settings db.c applies at
   open, user_version is the db-02 migration
   guard's separate slot, the auto-vacuum
   (db-33) and encoding (db-34) guards read
   only their own header fields, and every
   schema facet guard reads tables, indexes
   or triggers, none of which the stamp
   disturbs. So a file stamped by another
   application -- a foreign database the
   canonical schema was created or copied
   into, or a hand-stamped copy -- passes
   every facet while its identity silently
   claims another owner, and doctor calls
   it healthy. The open path never resets
   it, so the drift is permanent until an
   operator is told. SQLite exposes the
   fact directly as PRAGMA application_id,
   so this module reads that one value: no
   header parsing. It only reports; it
   never sets the pragma or rebuilds.
   Caller owns the handle. */
#ifndef TC_DB_APPLICATION_ID_GUARD_DB35_H
#define TC_DB_APPLICATION_ID_GUARD_DB35_H
#include <sqlite3.h>

/* Return codes for
   tc_db_application_id_guard_check. */
#define TC_DB_APPLICATION_ID_GUARD_OK       0
#define TC_DB_APPLICATION_ID_GUARD_EINVAL  (-1)
#define TC_DB_APPLICATION_ID_GUARD_ESQLITE (-2)

/* The only application_id db.c leaves
   behind; any nonzero value, positive or
   negative, is another application's
   stamp. */
#define TC_DB_APPLICATION_ID_NONE 0L

typedef struct {
    long application_id;
} tc_db_application_id_guard;

/* Fill *out with the database's
   application_id as SQLite reports it.
   *out is zeroed first, so on failure it
   reads 0 rather than stale data.
   Read-only: the no-argument PRAGMA form
   only queries. */
int tc_db_application_id_guard_check(
        sqlite3 *db,
        tc_db_application_id_guard *out);

/* 1 when the application_id is nonzero,
   0 when it is 0, or -1 when guard is
   NULL. */
long tc_db_application_id_guard_problems(
        const tc_db_application_id_guard *guard);

#endif
