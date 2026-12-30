/* db incremental-vacuum guard module
   test (db-41): header bytes 64..67
   are the incremental-vacuum flag,
   zero unless incremental vacuum is
   on and never set by db.c, which
   never sets auto_vacuum. The
   pragma guard reads only the four
   per-connection settings db.c
   applies and the auto-vacuum,
   encoding, application-id, page-
   size, default-cache-size, schema-
   format, reserved-header and
   reserved-space guards read only
   their own header fields, and the
   auto-vacuum guard's pragma derives
   from the largest-root-page field,
   so these bytes are the evidence
   only this guard reads. File
   databases, because the flag is a
   persistent header field; the
   foreign claim is written through
   the VFS xWrite method, since no
   pragma writes the flag on its own. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/incremental_vacuum_guard_db41.h"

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
  tc_db_incremental_vacuum_guard g;

  /* Argument guards. */
  CHECK(tc_db_incremental_vacuum_guard_check(NULL, &g)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db41-incremental-vacuum-current.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_incremental_vacuum_guard_check(empty, NULL)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_EINVAL);
  CHECK(tc_db_incremental_vacuum_guard_problems(NULL) == -1);

  /* Default database: flag zero, no
     problem, and a second
     audit agrees exactly (read-only);
     the pre-filled struct carries no
     stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_incremental_vacuum_guard_check(empty, &g)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_OK);
  CHECK(g.incremental_vacuum == 0);
  CHECK(tc_db_incremental_vacuum_guard_problems(&g) == 0);
  tc_db_incremental_vacuum_guard g2;
  CHECK(tc_db_incremental_vacuum_guard_check(empty, &g2)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign claim: flag set to one
     through the VFS, one problem, the
     raw value reported as stored, and
     the claim survives close/reopen
     -- it lives in the file header, not
     the connection. */
  sqlite3 *stamped = open_file(
    "/tmp/db41-incremental-vacuum-stamped.db",
    "CREATE TABLE t(x);");
  CHECK(stamped != NULL);
  sqlite3_file *file = NULL;
  CHECK(sqlite3_file_control(stamped, "main",
    SQLITE_FCNTL_FILE_POINTER, &file) == SQLITE_OK);
  CHECK(file != NULL && file->pMethods != NULL
        && file->pMethods->xWrite != NULL);
  unsigned char mark[4] = {0, 0, 0, 1};
  if (file && file->pMethods && file->pMethods->xWrite)
    CHECK(file->pMethods->xWrite(file, mark, 4, 64)
          == SQLITE_OK);
  CHECK(tc_db_incremental_vacuum_guard_check(stamped, &g)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_OK);
  CHECK(g.incremental_vacuum == 1);
  CHECK(tc_db_incremental_vacuum_guard_problems(&g) == 1);
  sqlite3_close(stamped);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db41-incremental-vacuum-stamped.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_incremental_vacuum_guard_check(again, &g)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_OK);
  CHECK(g.incremental_vacuum == 1);
  CHECK(tc_db_incremental_vacuum_guard_problems(&g) == 1);
  sqlite3_close(again);

  /* No main file: fails closed, the
     zeroed struct reads zero. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_incremental_vacuum_guard_check(mem, &g)
        == TC_DB_INCREMENTAL_VACUUM_GUARD_ESQLITE);
  CHECK(g.incremental_vacuum == 0);
  sqlite3_close(mem);

  if (fails) {
    printf("db-incremental-vacuum-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-incremental-vacuum-guard-ok\n");
  return 0;
}
