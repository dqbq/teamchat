/* db page-size guard module test
   (db-36): the database must keep SQLite's
   default page_size 4096, which db.c
   never changes. The pragma guard reads
   only the four per-connection settings
   db.c applies and the auto-vacuum,
   encoding and application-id guards read
   only their own header fields, so PRAGMA
   page_size is the evidence only this
   guard reads. File databases, because
   page_size is a persistent header field
   chosen before the first table exists. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/page_size_guard_db36.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static sqlite3 *open_file(const char *path,
                          const char *schema) {
  unlink(path);
  sqlite3 *db = NULL;
  if (sqlite3_open(path, &db) != SQLITE_OK) return NULL;
  char *err = NULL;
  if (sqlite3_exec(db, schema, NULL, NULL, &err) != SQLITE_OK) {
    sqlite3_close(db);
    return NULL;
  }
  return db;
}

int main(void) {
  tc_db_page_size_guard g;

  /* Argument guards. */
  CHECK(tc_db_page_size_guard_check(NULL, &g)
        == TC_DB_PAGE_SIZE_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db36-page-size-default.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_page_size_guard_check(empty, NULL)
        == TC_DB_PAGE_SIZE_GUARD_EINVAL);
  CHECK(tc_db_page_size_guard_problems(NULL) == -1);

  /* Default database: page_size 4096, no
     problem, and a second audit agrees
     exactly (read-only); the pre-filled
     struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_page_size_guard_check(empty, &g)
        == TC_DB_PAGE_SIZE_GUARD_OK);
  CHECK(g.page_size == 4096);
  CHECK(tc_db_page_size_guard_problems(&g) == 0);
  tc_db_page_size_guard g2;
  CHECK(tc_db_page_size_guard_check(empty, &g2)
        == TC_DB_PAGE_SIZE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign layouts: a smaller page and a
     larger page are each one problem, and
     the raw value is reported as stored. */
  sqlite3 *small = open_file(
    "/tmp/db36-page-size-small.db",
    "PRAGMA page_size=1024;"
    "CREATE TABLE t(x);");
  CHECK(small != NULL);
  CHECK(tc_db_page_size_guard_check(small, &g)
        == TC_DB_PAGE_SIZE_GUARD_OK);
  CHECK(g.page_size == 1024);
  CHECK(tc_db_page_size_guard_problems(&g) == 1);
  sqlite3_close(small);

  sqlite3 *large = open_file(
    "/tmp/db36-page-size-large.db",
    "PRAGMA page_size=8192;"
    "CREATE TABLE t(x);");
  CHECK(large != NULL);
  CHECK(tc_db_page_size_guard_check(large, &g)
        == TC_DB_PAGE_SIZE_GUARD_OK);
  CHECK(g.page_size == 8192);
  CHECK(tc_db_page_size_guard_problems(&g) == 1);
  sqlite3_close(large);

  if (fails) {
    printf("db-page-size-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-page-size-guard-ok\n");
  return 0;
}
