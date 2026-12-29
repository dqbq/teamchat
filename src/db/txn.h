/* db transaction module: multi-statement atomicity helper.
   busy_timeout alone does not make a multi-row write atomic; callers
   wrap related writes in begin/commit, rollback on any failure.
   No schema, no domain logic here: pure transaction control. */
#ifndef TEAMCHAT_DB_TXN_H
#define TEAMCHAT_DB_TXN_H
#include <sqlite3.h>

typedef enum {
    TC_TXN_DEFERRED = 0,
    TC_TXN_IMMEDIATE = 1,
    TC_TXN_EXCLUSIVE = 2
} tc_txn_mode;

/* Begin a transaction. Nested begin (already in a transaction) is
   rejected with SQLITE_MISUSE instead of silently joining.
   SQLITE_BUSY is retried with bounded backoff (max_attempts total
   tries, initial delay doubling from 1ms, capped at 50ms);
   max_attempts < 1 means a single try. Returns SQLITE_OK or the
   last SQLite result code. */
int tc_txn_begin(sqlite3 *db, tc_txn_mode mode, int max_attempts);

/* Commit / rollback. Calling either outside a transaction is
   rejected with SQLITE_MISUSE. */
int tc_txn_commit(sqlite3 *db);
int tc_txn_rollback(sqlite3 *db);

/* 1 when a transaction is open on this connection, else 0. */
int tc_txn_in_transaction(sqlite3 *db);

/* Savepoints: partial rollback inside an open transaction, so one
   failed sub-write need not discard the whole outer write.
   Names are identifiers only ([A-Za-z_][A-Za-z0-9_]*, max 64
   chars); anything else is SQLITE_MISUSE, never interpolated.
   All three require an open transaction (SQLITE_MISUSE outside).
   rollback_to undoes work after the savepoint but keeps both the
   transaction and the savepoint open: release it afterwards to
   discard it, or roll back to it again. release merges the
   savepoint (and any savepoints opened after it) into the outer
   transaction. Unknown names return SQLite's error code. */
int tc_txn_savepoint(sqlite3 *db, const char *name);
int tc_txn_release(sqlite3 *db, const char *name);
int tc_txn_rollback_to(sqlite3 *db, const char *name);

#endif
