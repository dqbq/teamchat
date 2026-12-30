/* db payload-fraction guard module test
   (db-40): header bytes 21, 22 and 23
   are the maximum/minimum embedded and
   leaf payload fractions, fixed by the
   file format at 64, 32 and 32, which
   db.c never changes. The pragma guard
   reads only the four per-connection
   settings db.c applies and the
   auto-vacuum, encoding, application-
   id, page-size, default-cache-size,
   schema-format and reserved-header
   guards read only their own header
   fields, so the fractions are the
   evidence only this guard reads. File
   databases, because the fractions are
   a persistent header field; the
   foreign fraction is written through
   the VFS xWrite method, the only way
   such a byte comes to exist, since
   SQLite itself always writes the
   constants and no pragma touches
   them. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/payload_fraction_guard_db40.h"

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
  tc_db_payload_fraction_guard g;

  /* Argument guards. */
  CHECK(tc_db_payload_fraction_guard_check(NULL, &g)
        == TC_DB_PAYLOAD_FRACTION_GUARD_EINVAL);
  sqlite3 *empty = open_file(
    "/tmp/db40-payload-fraction-current.db",
    "CREATE TABLE t(x);");
  CHECK(empty != NULL);
  CHECK(tc_db_payload_fraction_guard_check(empty, NULL)
        == TC_DB_PAYLOAD_FRACTION_GUARD_EINVAL);
  CHECK(tc_db_payload_fraction_guard_problems(NULL) == -1);

  /* Default database: fractions 64/32/32,
     no problem, and a second audit
     agrees exactly (read-only); the
     pre-filled struct carries no stale
     verdict. */
  memset(&g, 7, sizeof g);
  CHECK(tc_db_payload_fraction_guard_check(empty, &g)
        == TC_DB_PAYLOAD_FRACTION_GUARD_OK);
  CHECK(g.max_fraction == 64);
  CHECK(g.min_fraction == 32);
  CHECK(g.leaf_fraction == 32);
  CHECK(tc_db_payload_fraction_guard_problems(&g) == 0);
  tc_db_payload_fraction_guard g2;
  CHECK(tc_db_payload_fraction_guard_check(empty, &g2)
        == TC_DB_PAYLOAD_FRACTION_GUARD_OK);
  CHECK(memcmp(&g, &g2, sizeof g) == 0);
  sqlite3_close(empty);

  /* Foreign fraction: maximum byte set
     through the VFS, one problem, the
     raw fractions reported as stored,
     and the stamp survives close/reopen
     -- it lives in the file header, not
     the connection. */
  sqlite3 *stamped = open_file(
    "/tmp/db40-payload-fraction-stamped.db",
    "CREATE TABLE t(x);");
  CHECK(stamped != NULL);
  sqlite3_file *file = NULL;
  CHECK(sqlite3_file_control(stamped, "main",
    SQLITE_FCNTL_FILE_POINTER, &file) == SQLITE_OK);
  CHECK(file != NULL && file->pMethods != NULL
        && file->pMethods->xWrite != NULL);
  unsigned char mark = 63;
  if (file && file->pMethods && file->pMethods->xWrite)
    CHECK(file->pMethods->xWrite(file, &mark, 1, 21)
          == SQLITE_OK);
  CHECK(tc_db_payload_fraction_guard_check(stamped, &g)
        == TC_DB_PAYLOAD_FRACTION_GUARD_OK);
  CHECK(g.max_fraction == 63);
  CHECK(g.min_fraction == 32);
  CHECK(g.leaf_fraction == 32);
  CHECK(tc_db_payload_fraction_guard_problems(&g) == 1);
  sqlite3_close(stamped);
  sqlite3 *again = NULL;
  CHECK(sqlite3_open(
    "/tmp/db40-payload-fraction-stamped.db",
    &again) == SQLITE_OK);
  CHECK(tc_db_payload_fraction_guard_check(again, &g)
        == TC_DB_PAYLOAD_FRACTION_GUARD_OK);
  CHECK(g.max_fraction == 63);
  CHECK(tc_db_payload_fraction_guard_problems(&g) == 1);
  sqlite3_close(again);

  /* No main file: fails closed, the
     zeroed struct names three problems. */
  sqlite3 *mem = NULL;
  CHECK(sqlite3_open(":memory:", &mem) == SQLITE_OK);
  memset(&g, 7, sizeof g);
  CHECK(tc_db_payload_fraction_guard_check(mem, &g)
        == TC_DB_PAYLOAD_FRACTION_GUARD_ESQLITE);
  CHECK(g.max_fraction == 0);
  CHECK(g.min_fraction == 0);
  CHECK(g.leaf_fraction == 0);
  CHECK(tc_db_payload_fraction_guard_problems(&g) == 3);
  sqlite3_close(mem);

  if (fails) {
    printf("db-payload-fraction-guard FAIL %d\n", fails);
    return 1;
  }
  printf("db-payload-fraction-guard-ok\n");
  return 0;
}
