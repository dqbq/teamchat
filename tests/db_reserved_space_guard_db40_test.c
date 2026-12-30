/* db reserved-space guard module test
   (db-40): header byte 20 is the
   reserved space at the end of every
   page, zero in plain SQLite
   databases and never set by db.c,
   which loads no extension. The
   pragma guard reads only the four
   per-connection settings db.c
   applies and the auto-vacuum,
   encoding, application-id, page-
   size, default-cache-size, schema-
   format and reserved-header guards
   read only their own header fields,
   so this byte is the evidence only
   this guard reads. File databases,
   because reserved space is a
   persistent header field; the
   foreign claim is written through
   the VFS xWrite method, the only
   way such a byte comes to exist
   without an extension, since SQLite
   itself writes zero and no pragma
   touches it. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/reserved_space_guard_db40.h"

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
  tc_db_reserved_space_guard g;

  /* Argument guards. */
  CHECK(tc_db_reserved_space_guard_check(NULL, &g)
        == TC_DB_RESERVED_SPACE_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db40-reserved-space-current.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_reserved_space_guard_check(empty, NULL)
        == TC_DB_RESERVED_SPACE_GUARD_EINVAL);
  CHECK(tc_db_reserved_space_guard_problems(NULL) == -1);

  /* Default database: no reserved
     space, no problem, and a second
     audit agrees exactly (read-only);
     the pre-filled struct carries no
     stale verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_reserved_space_guard_check(empty, &g)
        == TC_DB_RESERVED_SPACE_GUARD_OK);
  CHECK(g.reserved_space == 0);
  CHECK(tc_db_reserved_space_guard_problems(&g) == 0);
  tc_db_reserved_space_guard g2;
  CHECK(tc_db_reserved_space_guard_check(empty, &g2)
        == TC_DB_RESERVED_SPACE_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign claim: eight reserved bytes
     set through the VFS, one problem,
     the raw count reported as stored,
     and the claim survives close/reopen
     -- it lives in the file header, not
     the connection. */
  sqlite3 *stamped = open_file(
    "/tmp/db40-reserved-space-stamped.db",
    "CREATE TABLE t(x);");
  CHECK(stamped != NULL);
  sqlite3_file *file = NULL;
  CHECK(sqlite3_file_control(stamped, "main",
    SQLITE_FCNTL_FILE_POINTER, &file) == SQLITE_OK);
  CHECK(file != NULL && file->pMethods != NULL
        && file->pMethods->xWrite != NULL);
  unsigned char mark = 8;
  if (file && file->pMethods && file->pMethods->xWrite)
    CHECK(file->pMethods->xWrite(file, &mark, 1, 20)
          == SQLITE_OK);
  CHECK(tc_db_reserved_space_guard_check(stamped, &g)
        == TC_DB_RESERVED_SPACE_GUARD_OK);
  CHECK(g.reserved_space == 8);
  CHECK(tc_db_reserved_space_guard_problems(&g) == 1);
  sqlite3_close(stamped);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db40-reserved-space-stamped.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_reserved_space_guard_check(again, &g)
        == TC_DB_RESERVED_SPACE_GUARD_OK);
  CHECK(g.reserved_space == 8);
  CHECK(tc_db_reserved_space_guard_problems(&g) == 1);
  sqlite3_close(again);

  /* No main file: fails closed, the
     zeroed struct reads zero. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_reserved_space_guard_check(mem, &g)
        == TC_DB_RESERVED_SPACE_GUARD_ESQLITE);
  CHECK(g.reserved_space == 0);
  sqlite3_close(mem);

  if (fails) {
    printf("db-reserved-space-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-reserved-space-guard-ok\n");
  return 0;
}
