/* db version-valid-for guard module
   test (db-40): header bytes 24..27
   are the file change counter and
   bytes 92..95 the version-valid-for
   number SQLite stamps equal to it on
   every header write, which db.c
   never separates. The pragma guard
   reads only the four per-connection
   settings db.c applies and the
   auto-vacuum, encoding, application-
   id, page-size, default-cache-size,
   schema-format and reserved-header
   guards read only their own header
   fields, so the pair is the evidence
   only this guard reads. File
   databases, because both numbers are
   persistent header fields; the torn
   stamp is written through the VFS
   xWrite method, the only way such a
   mismatch comes to exist, since
   SQLite itself always writes them
   equal and no pragma touches them. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/version_valid_for_guard_db40.h"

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
  tc_db_version_valid_for_guard g;

  /* Argument guards. */
  CHECK(tc_db_version_valid_for_guard_check(NULL, &g)
        == TC_DB_VERSION_VALID_FOR_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db40-version-valid-for-current.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_version_valid_for_guard_check(empty, NULL)
        == TC_DB_VERSION_VALID_FOR_GUARD_EINVAL);
  CHECK(tc_db_version_valid_for_guard_problems(NULL) == -1);

  /* Default database: the two numbers
     equal and nonzero (the CREATE
     TABLE wrote the header), no
     problem, and a second audit agrees
     exactly (read-only); the pre-filled
     struct carries no stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_version_valid_for_guard_check(empty, &g)
        == TC_DB_VERSION_VALID_FOR_GUARD_OK);
  CHECK(g.change_counter > 0);
  CHECK(g.version_valid_for == g.change_counter);
  CHECK(tc_db_version_valid_for_guard_problems(&g) == 0);
  tc_db_version_valid_for_guard g2;
  CHECK(tc_db_version_valid_for_guard_check(empty, &g2)
        == TC_DB_VERSION_VALID_FOR_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Torn stamp: version-valid-for set
     one past the change counter through
     the VFS, one problem, the raw
     numbers reported as stored, and
     the stamp survives close/reopen --
     it lives in the file header, not
     the connection. */
  sqlite3 *stamped = open_file(
    "/tmp/db40-version-valid-for-stamped.db",
    "CREATE TABLE t(x);");
  CHECK(stamped != NULL);
  CHECK(tc_db_version_valid_for_guard_check(stamped, &g)
        == TC_DB_VERSION_VALID_FOR_GUARD_OK);
  long counter = g.change_counter;
  sqlite3_file *file = NULL;
  CHECK(sqlite3_file_control(stamped, "main",
    SQLITE_FCNTL_FILE_POINTER, &file) == SQLITE_OK);
  CHECK(file != NULL && file->pMethods != NULL
        && file->pMethods->xWrite != NULL);
  long torn = counter + 1;
  unsigned char mark[4] = {
    (unsigned char)(torn >> 24),
    (unsigned char)(torn >> 16),
    (unsigned char)(torn >> 8),
    (unsigned char)torn};
  if (file && file->pMethods && file->pMethods->xWrite)
    CHECK(file->pMethods->xWrite(file, mark, 4, 92)
          == SQLITE_OK);
  CHECK(tc_db_version_valid_for_guard_check(stamped, &g)
        == TC_DB_VERSION_VALID_FOR_GUARD_OK);
  CHECK(g.change_counter == counter);
  CHECK(g.version_valid_for == torn);
  CHECK(tc_db_version_valid_for_guard_problems(&g) == 1);
  sqlite3_close(stamped);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db40-version-valid-for-stamped.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_version_valid_for_guard_check(again, &g)
        == TC_DB_VERSION_VALID_FOR_GUARD_OK);
  CHECK(g.version_valid_for == torn);
  CHECK(tc_db_version_valid_for_guard_problems(&g) == 1);
  sqlite3_close(again);

  /* No main file: fails closed, the
     zeroed struct reads 0/0. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_version_valid_for_guard_check(mem, &g)
        == TC_DB_VERSION_VALID_FOR_GUARD_ESQLITE);
  CHECK(g.change_counter == 0);
  CHECK(g.version_valid_for == 0);
  sqlite3_close(mem);

  if (fails) {
    printf("db-version-valid-for-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-version-valid-for-guard-ok\n");
  return 0;
}
