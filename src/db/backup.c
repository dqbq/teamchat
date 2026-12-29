/* db backup module (db-02): see backup.h. No printf: src/db stays
   below core/api layers (module boundary guard). */
#define _POSIX_C_SOURCE 200809L
#include "backup.h"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>

int tc_backup_checkpoint(sqlite3 *src) {
  if (!src) return TC_BACKUP_EINVAL;
  int log = 0, ckpt = 0;
  int rc = sqlite3_wal_checkpoint_v2(src, "main",
                                     SQLITE_CHECKPOINT_TRUNCATE,
                                     &log, &ckpt);
  return rc == SQLITE_OK ? TC_BACKUP_OK : TC_BACKUP_ESQLITE;
}

int tc_backup_snapshot(sqlite3 *src, const char *dest_path) {
  if (!src || !dest_path || !dest_path[0]) return TC_BACKUP_EINVAL;
  if (access(dest_path, F_OK) == 0) return TC_BACKUP_EEXIST;

  /* Checkpoint first so the snapshot carries less WAL, but a busy
     checkpoint is not an error: backup API stays consistent. */
  (void)tc_backup_checkpoint(src);

  /* Temp path built by hand: src/db must stay print-free. */
  char tmp_path[1024];
  size_t dlen = strlen(dest_path);
  if (dlen + 24 >= sizeof tmp_path) return TC_BACKUP_EINVAL;
  memcpy(tmp_path, dest_path, dlen);
  memcpy(tmp_path + dlen, ".tmp-", 6);
  size_t pos = dlen + 5;
  long pid = (long)getpid();
  char digits[24];
  int nd = 0;
  do { digits[nd++] = (char)('0' + pid % 10); pid /= 10; } while (pid);
  while (nd > 0) tmp_path[pos++] = digits[--nd];
  tmp_path[pos] = '\0';
  unlink(tmp_path); /* stale temp from a crashed earlier attempt */

  sqlite3 *dst = NULL;
  if (sqlite3_open(tmp_path, &dst) != SQLITE_OK) {
    if (dst) sqlite3_close(dst);
    unlink(tmp_path);
    return TC_BACKUP_ESQLITE;
  }
  sqlite3_busy_timeout(dst, 5000);

  sqlite3_backup *bk = sqlite3_backup_init(dst, "main", src, "main");
  if (!bk) {
    sqlite3_close(dst);
    unlink(tmp_path);
    return TC_BACKUP_ESQLITE;
  }
  /* Copy all pages; concurrent writers can return BUSY/LOCKED,
     retry briefly instead of failing the whole backup. */
  int rc = SQLITE_BUSY;
  for (int attempt = 0; attempt < 50; attempt++) {
    rc = sqlite3_backup_step(bk, -1);
    if (rc != SQLITE_BUSY && rc != SQLITE_LOCKED) break;
    sqlite3_sleep(100);
  }
  int fin = sqlite3_backup_finish(bk);
  if (rc != SQLITE_DONE || fin != SQLITE_OK) {
    sqlite3_close(dst);
    unlink(tmp_path);
    return TC_BACKUP_ESQLITE;
  }
  if (sqlite3_close(dst) != SQLITE_OK) {
    unlink(tmp_path);
    return TC_BACKUP_ESQLITE;
  }

  /* Durable before visible: fsync the snapshot, then publish with
     link() so an existing destination is never overwritten and
     readers never see a partial file. */
  int fd = open(tmp_path, O_RDONLY);
  if (fd < 0) { unlink(tmp_path); return TC_BACKUP_EIO; }
  int sync_rc = fsync(fd);
  close(fd);
  if (sync_rc != 0) { unlink(tmp_path); return TC_BACKUP_EIO; }
  if (link(tmp_path, dest_path) != 0) {
    unlink(tmp_path);
    return access(dest_path, F_OK) == 0 ? TC_BACKUP_EEXIST
                                        : TC_BACKUP_EIO;
  }
  unlink(tmp_path);
  return TC_BACKUP_OK;
}

int tc_backup_verify(const char *path) {
  if (!path || !path[0]) return TC_BACKUP_EINVAL;
  sqlite3 *db = NULL;
  if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL)
        != SQLITE_OK) {
    if (db) sqlite3_close(db);
    return TC_BACKUP_ESQLITE;
  }
  sqlite3_stmt *st = NULL;
  int ok = 0;
  if (sqlite3_prepare_v2(db, "PRAGMA integrity_check", -1, &st, NULL)
        == SQLITE_OK
      && sqlite3_step(st) == SQLITE_ROW) {
    const unsigned char *txt = sqlite3_column_text(st, 0);
    ok = txt && strcmp((const char *)txt, "ok") == 0;
  }
  sqlite3_finalize(st);
  sqlite3_close(db);
  return ok ? TC_BACKUP_OK : TC_BACKUP_ESQLITE;
}
