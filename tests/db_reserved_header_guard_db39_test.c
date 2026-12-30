/* db reserved-header guard module test
   (db-39): header bytes 72..91 are
   reserved for expansion and must stay
   zero, which db.c never changes. The
   pragma guard reads only the four
   per-connection settings db.c applies
   and the auto-vacuum, encoding,
   application-id, page-size, default-
   cache-size and schema-format guards
   read only their own header fields, so
   the reserved bytes are the evidence
   only this guard reads. File databases,
   because the reserved bytes are a
   persistent header field; the foreign
   stamp is written through the VFS
   xWrite method, the only way such a
   byte comes to exist, since SQLite
   itself always writes them zero and
   no pragma touches them. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/reserved_header_guard_db39.h"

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
  tc_db_reserved_header_guard g;

  /* Argument guards. */
  CHECK(tc_db_reserved_header_guard_check(NULL, &g)
        == TC_DB_RESERVED_HEADER_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db39-reserved-header-current.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_reserved_header_guard_check(empty, NULL)
        == TC_DB_RESERVED_HEADER_GUARD_EINVAL);
  CHECK(tc_db_reserved_header_guard_problems(NULL) == -1);

  /* Default database: all 20 reserved
     bytes zero, no problem, and a second
     audit agrees exactly (read-only); the
     pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_reserved_header_guard_check(empty, &g)
        == TC_DB_RESERVED_HEADER_GUARD_OK);
  CHECK(g.zero_bytes == 20);
  CHECK(tc_db_reserved_header_guard_problems(&g) == 0);
  tc_db_reserved_header_guard g2;
  CHECK(tc_db_reserved_header_guard_check(empty, &g2)
        == TC_DB_RESERVED_HEADER_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign stamp: one reserved byte set
     through the VFS, one problem, the raw
     zero count reported as stored, and
     the stamp survives close/reopen -- it
     lives in the file header, not the
     connection. */
  sqlite3 *stamped = open_file(
    "/tmp/db39-reserved-header-stamped.db",
    "CREATE TABLE t(x);");
  CHECK(stamped != NULL);
  sqlite3_file *file = NULL;
  CHECK(sqlite3_file_control(stamped, "main",
    SQLITE_FCNTL_FILE_POINTER, &file) == SQLITE_OK);
  CHECK(file != NULL && file->pMethods != NULL
        && file->pMethods->xWrite != NULL);
  unsigned char mark = 0xa5;
  if (file && file->pMethods && file->pMethods->xWrite)
    CHECK(file->pMethods->xWrite(file, &mark, 1, 72)
          == SQLITE_OK);
  CHECK(tc_db_reserved_header_guard_check(stamped, &g)
        == TC_DB_RESERVED_HEADER_GUARD_OK);
  CHECK(g.zero_bytes == 19);
  CHECK(tc_db_reserved_header_guard_problems(&g) == 1);
  sqlite3_close(stamped);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db39-reserved-header-stamped.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_reserved_header_guard_check(again, &g)
        == TC_DB_RESERVED_HEADER_GUARD_OK);
  CHECK(g.zero_bytes == 19);
  CHECK(tc_db_reserved_header_guard_problems(&g) == 1);
  sqlite3_close(again);

  /* No main file: fails closed, the
     zeroed struct names one problem. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_reserved_header_guard_check(mem, &g)
        == TC_DB_RESERVED_HEADER_GUARD_ESQLITE);
  CHECK(g.zero_bytes == 0);
  CHECK(tc_db_reserved_header_guard_problems(&g) == 1);
  sqlite3_close(mem);

  if (fails) {
    printf("db-reserved-header-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-reserved-header-guard-ok\n");
  return 0;
}
