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

    /* savepoints: partial rollback keeps outer work */
    CHECK(tc_txn_savepoint(db, "s1") == SQLITE_MISUSE, "savepoint outside txn rejected");
    CHECK(tc_txn_release(db, "s1") == SQLITE_MISUSE, "release outside txn rejected");
    CHECK(tc_txn_rollback_to(db, "s1") == SQLITE_MISUSE, "rollback_to outside txn rejected");
    CHECK(tc_txn_begin(db, TC_TXN_IMMEDIATE, 5) == SQLITE_OK, "sp begin");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(10)", NULL, NULL, NULL) == SQLITE_OK, "outer insert");
    CHECK(tc_txn_savepoint(db, "s1") == SQLITE_OK, "savepoint s1");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(11)", NULL, NULL, NULL) == SQLITE_OK, "inner insert");
    CHECK(count_rows(db) == 5, "inner row present before rollback_to");
    CHECK(tc_txn_rollback_to(db, "s1") == SQLITE_OK, "rollback_to s1");
    CHECK(count_rows(db) == 4, "partial rollback keeps outer row only");
    CHECK(tc_txn_in_transaction(db) == 1, "rollback_to keeps txn open");
    CHECK(tc_txn_release(db, "s1") == SQLITE_OK, "release after rollback_to");
    CHECK(tc_txn_commit(db) == SQLITE_OK, "sp commit");
    CHECK(count_rows(db) == 4, "outer row committed, inner gone");

    /* nested savepoints + release merges into outer */
    CHECK(tc_txn_begin(db, TC_TXN_IMMEDIATE, 5) == SQLITE_OK, "nested begin");
    CHECK(tc_txn_savepoint(db, "outer_sp") == SQLITE_OK, "outer savepoint");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(12)", NULL, NULL, NULL) == SQLITE_OK, "outer sp insert");
    CHECK(tc_txn_savepoint(db, "inner_sp") == SQLITE_OK, "inner savepoint");
    CHECK(sqlite3_exec(db, "INSERT INTO t VALUES(13)", NULL, NULL, NULL) == SQLITE_OK, "inner sp insert");
    CHECK(tc_txn_rollback_to(db, "inner_sp") == SQLITE_OK, "rollback inner only");
    CHECK(tc_txn_release(db, "inner_sp") == SQLITE_OK, "release inner");
    CHECK(tc_txn_release(db, "outer_sp") == SQLITE_OK, "release outer merges");
    CHECK(tc_txn_commit(db) == SQLITE_OK, "nested commit");
    CHECK(count_rows(db) == 5, "nested: 12 kept, 13 gone");

    /* invalid / unknown names: misuse or sqlite error, table intact */
    CHECK(tc_txn_begin(db, TC_TXN_IMMEDIATE, 5) == SQLITE_OK, "name begin");
    CHECK(tc_txn_savepoint(db, "x;DROP TABLE t") == SQLITE_MISUSE, "injection name rejected");
    CHECK(tc_txn_savepoint(db, "1abc") == SQLITE_MISUSE, "digit-first name rejected");
    CHECK(tc_txn_savepoint(db, "a b") == SQLITE_MISUSE, "space name rejected");
    CHECK(tc_txn_savepoint(db, "") == SQLITE_MISUSE, "empty name rejected");
    CHECK(tc_txn_savepoint(db, NULL) == SQLITE_MISUSE, "null name rejected");
    CHECK(tc_txn_rollback_to(db, "nope_sp") != SQLITE_OK, "unknown rollback_to errors");
    CHECK(tc_txn_release(db, "nope_sp") != SQLITE_OK, "unknown release errors");
    CHECK(count_rows(db) == 5, "table intact after bad names");
    CHECK(tc_txn_rollback(db) == SQLITE_OK, "name txn rollback");

    CHECK(tc_txn_begin(NULL, TC_TXN_IMMEDIATE, 5) == SQLITE_MISUSE, "null db rejected");
    CHECK(tc_txn_savepoint(NULL, "s1") == SQLITE_MISUSE, "null db savepoint rejected");
    sqlite3_close(other);
    sqlite3_close(db);
    remove(path);
    if (fails) { printf("db-txn-FAIL %d\n", fails); return 1; }
    printf("db-txn-ok\n");
    return 0;
}
