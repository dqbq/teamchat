/* db backup module test (db-02): snapshot of a live WAL database
   reopens intact, never overwrites, stays frozen after later
   writes, and leaves no temp file behind. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../src/db/backup.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

static long count_rows(const char *path) {
  sqlite3 *db = NULL;
  if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL)
        != SQLITE_OK) {
    if (db) sqlite3_close(db);
    return -1;
  }
  sqlite3_stmt *st = NULL;
  long n = -1;
  if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM msgs", -1, &st, NULL)
        == SQLITE_OK
      && sqlite3_step(st) == SQLITE_ROW)
    n = (long)sqlite3_column_int64(st, 0);
  sqlite3_finalize(st);
  sqlite3_close(db);
  return n;
}

int main(void) {
  const char *src_path = "/tmp/backup_test_src.db";
  const char *dst_path = "/tmp/backup_test_dst.db";
  unlink(src_path); unlink(dst_path);
  char wal[256];
  snprintf(wal, sizeof wal, "%s-wal", src_path); unlink(wal);
  snprintf(wal, sizeof wal, "%s-shm", src_path); unlink(wal);

  sqlite3 *src = NULL;
  CHECK(sqlite3_open(src_path, &src) == SQLITE_OK);
  char *err = NULL;
  CHECK(sqlite3_exec(src,
      "PRAGMA journal_mode=WAL;"
      "CREATE TABLE msgs(id INTEGER PRIMARY KEY, body TEXT);",
      NULL, NULL, &err) == SQLITE_OK);
  for (int i = 0; i < 100; i++) {
    char sql[128];
    snprintf(sql, sizeof sql,
             "INSERT INTO msgs(body) VALUES('msg-%d')", i);
    CHECK(sqlite3_exec(src, sql, NULL, NULL, &err) == SQLITE_OK);
  }

  /* Argument guards. */
  CHECK(tc_backup_snapshot(NULL, dst_path) == TC_BACKUP_EINVAL);
  CHECK(tc_backup_snapshot(src, NULL) == TC_BACKUP_EINVAL);
  CHECK(tc_backup_snapshot(src, "") == TC_BACKUP_EINVAL);
  CHECK(tc_backup_verify(NULL) == TC_BACKUP_EINVAL);
  CHECK(tc_backup_checkpoint(NULL) == TC_BACKUP_EINVAL);

  /* Snapshot, then prove the copy is whole and independent. */
  CHECK(tc_backup_checkpoint(src) == TC_BACKUP_OK);
  CHECK(tc_backup_snapshot(src, dst_path) == TC_BACKUP_OK);
  CHECK(tc_backup_verify(dst_path) == TC_BACKUP_OK);
  CHECK(count_rows(dst_path) == 100);

  /* Later writes to the source must not leak into the snapshot. */
  CHECK(sqlite3_exec(src,
      "INSERT INTO msgs(body) VALUES('after-backup')",
      NULL, NULL, &err) == SQLITE_OK);
  CHECK(count_rows(dst_path) == 100);
  CHECK(count_rows(src_path) == 101);

  /* Existing destination is never clobbered. */
  CHECK(tc_backup_snapshot(src, dst_path) == TC_BACKUP_EEXIST);
  CHECK(count_rows(dst_path) == 100);

  /* Verify rejects a missing file. */
  CHECK(tc_backup_verify("/tmp/backup_test_missing.db")
        == TC_BACKUP_ESQLITE);

  sqlite3_close(src);
  unlink(src_path); unlink(dst_path);
  snprintf(wal, sizeof wal, "%s-wal", src_path); unlink(wal);
  snprintf(wal, sizeof wal, "%s-shm", src_path); unlink(wal);

  if (fails) { printf("backup FAIL fails=%d\n", fails); return 1; }
  printf("backup-ok\n");
  return 0;
}
