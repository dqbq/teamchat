/* db backup module (db-02): consistent snapshot of a live database.
   A plain file copy of a WAL database can tear while writers are
   active, so snapshots go through the sqlite3_backup API instead.
   Pure module: caller owns the source handle, no schema knowledge,
   no globals, no printing. */
#ifndef TEAMCHAT_DB_BACKUP_H
#define TEAMCHAT_DB_BACKUP_H
#include <sqlite3.h>

/* Return codes for tc_backup_snapshot / tc_backup_verify. */
#define TC_BACKUP_OK        0
#define TC_BACKUP_EINVAL   (-1)  /* NULL/empty argument            */
#define TC_BACKUP_EEXIST   (-2)  /* destination already exists     */
#define TC_BACKUP_ESQLITE  (-3)  /* sqlite open/backup/step failed */
#define TC_BACKUP_EIO      (-4)  /* fsync/publish failed           */

/* Best-effort WAL checkpoint (TRUNCATE) on the main database.
   Returns TC_BACKUP_OK when the checkpoint completed, ESQLITE
   when readers/writers kept it busy. Never fatal for a snapshot:
   the backup API is consistent with or without a checkpoint. */
int tc_backup_checkpoint(sqlite3 *src);

/* Write a consistent snapshot of src to dest_path.
   Refuses to overwrite an existing destination (EEXIST): backups
   are never silently clobbered. The snapshot is built in a temp
   file beside the destination, fsynced, then published atomically
   with link()+unlink(), so dest_path either appears complete or
   not at all, even if the process dies mid-backup. On failure the
   temp file is removed and dest_path is left absent. */
int tc_backup_snapshot(sqlite3 *src, const char *dest_path);

/* Open path read-only and run PRAGMA integrity_check.
   TC_BACKUP_OK only when sqlite reports exactly "ok". */
int tc_backup_verify(const char *path);

#endif
