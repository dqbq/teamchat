/* db-01 txn module test: commit visible, rollback invisible,
   nested begin / stray commit+rollback rejected, busy writer
   retry succeeds once the holder commits. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/db/txn.h"

static int fails = 0;
#define CHECK(cond, msg) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, msg); fails++; } } while (0)

static int count_rows(sqlite3 *db) {
    sqlite3_stmt *st = NULL;
    int n = -1;
    if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM t", -1, &st, NULL) == SQLITE_OK
        && sqlite3_step(st) == SQLITE_ROW)
        n = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    return n;
}

int main(void) {
    const char *path = "/tmp/db_txn_test.db";
    sqlite3 *db = NULL, *other = NULL;
    remove(path);
    CHECK(sqlite3_open(path, &db) == SQLITE_OK, "open");
    sqlite3_busy_timeout(db, 0); /* retry logic must do the waiting */
    CHECK(sqlite3_exec(db, "CREATE TABLE t(x INTEGER)", NULL, NULL, NULL) == SQLITE_OK, "create");

    /* commit visible */
    CHECK(tc_txn_begin(db, TC_TXN_IMMEDIATE, 5) == SQLITE_OK, "begin immediate");
    CHECK(tc_txn_in_transaction(db) == 1, "in txn");
    CHECK(tc_txn_begin(db, TC_TXN_IMMEDIATE, 5) == SQLITE_MISUSE, "nested begin rejected");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(1)", NULL, NULL, NULL) == SQLITE_OK, "insert 1");
    CHECK(tc_txn_commit(db) == SQLITE_OK, "commit");
    CHECK(tc_txn_in_transaction(db) == 0, "out of txn");
    CHECK(count_rows(db) == 1, "commit visible");
    CHECK(tc_txn_commit(db) == SQLITE_MISUSE, "stray commit rejected");
    CHECK(tc_txn_rollback(db) == SQLITE_MISUSE, "stray rollback rejected");

    /* rollback invisible */
    CHECK(tc_txn_begin(db, TC_TXN_DEFERRED, 5) == SQLITE_OK, "begin deferred");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(2)", NULL, NULL, NULL) == SQLITE_OK, "insert 2");
    CHECK(tc_txn_rollback(db) == SQLITE_OK, "rollback");
    CHECK(count_rows(db) == 1, "rollback invisible");

    /* busy writer: holder keeps IMMEDIATE, contender with 1 try fails
       BUSY; after holder commits, contender retry succeeds. */
    CHECK(sqlite3_open(path, &other) == SQLITE_OK, "open other");
    sqlite3_busy_timeout(other, 0);
    CHECK(tc_txn_begin(db, TC_TXN_IMMEDIATE, 5) == SQLITE_OK, "holder begin");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(3)", NULL, NULL, NULL) == SQLITE_OK, "holder insert");
    CHECK(tc_txn_begin(other, TC_TXN_IMMEDIATE, 1) == SQLITE_BUSY, "contender busy");
    CHECK(tc_txn_in_transaction(other) == 0, "contender not in txn");
    CHECK(tc_txn_commit(db) == SQLITE_OK, "holder commit");
    CHECK(tc_txn_begin(other, TC_TXN_IMMEDIATE, 10) == SQLITE_OK, "contender retry ok");
    CHECK(sqlite3_exec(other, "INSERT INTO t VALUES(4)", NULL, NULL, NULL) == SQLITE_OK, "contender insert");
    CHECK(tc_txn_commit(other) == SQLITE_OK, "contender commit");
    CHECK(count_rows(db) == 3, "all committed rows visible");

    CHECK(tc_txn_begin(NULL, TC_TXN_IMMEDIATE, 5) == SQLITE_MISUSE, "null db rejected");
    sqlite3_close(other);
    sqlite3_close(db);
    remove(path);
    if (fails) { printf("db-txn-FAIL %d\n", fails); return 1; }
    printf("db-txn-ok\n");
    return 0;
}
