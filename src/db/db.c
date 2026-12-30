#include "db.h"
#include <stddef.h>
#include <string.h>
/* Schema version this binary can open, stamped into
   PRAGMA user_version once migrations succeed (db-02).
   0 is a legacy/pre-versioning database (every DB created
   before this guard): it migrates as before, then stamps 1.
   Anything above TC_DB_USER_VERSION was written by a newer
   binary whose schema this one does not understand, and a
   negative value was never written by any teamchat binary;
   both are refused before any schema mutation, so an old
   binary can never CREATE/ALTER its way into a future DB. */
#define TC_DB_USER_VERSION 1
#define TC_DB_STR_(x) #x
#define TC_DB_STR(x) TC_DB_STR_(x)
static int exec_all(sqlite3 *db, const char *sql){
  char *err=NULL;
  int rc=sqlite3_exec(db,sql,NULL,NULL,&err);
  if(err) sqlite3_free(err);
  return rc==SQLITE_OK?0:-1;
}
static int read_user_version(sqlite3 *db, long *out){
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,"PRAGMA user_version",-1,&st,NULL)!=SQLITE_OK)
    return -1;
  int rc=sqlite3_step(st);
  if(rc==SQLITE_ROW) *out=(long)sqlite3_column_int64(st,0);
  sqlite3_finalize(st);
  return rc==SQLITE_ROW?0:-1;
}

/* FK table-rebuild migration (db-09).
   CREATE TABLE IF NOT EXISTS keeps a pre-existing
   members/tasks/messages table declared without the
   REFERENCES rooms(id)/agents(id) clauses below, so
   foreign_keys=ON enforces nothing on it forever (the fk
   guard, db-02/db-08, only reports that). This migration
   rebuilds such a table into the canonical declaration,
   preserving every row and id, when -- and only when --
   that is provably safe:
   - the table is a real table whose columns are exactly
     the canonical names in canonical order (anything else
     could carry data a rebuild would drop, so it is left
     untouched for doctor to report);
   - no blocker row exists: a dangling (non-NULL) room_id/
     agent_id orphan, a NULL in a canonical NOT NULL
     column, a NULL/duplicate id, or a duplicate member
     pair would violate the new table, so that table is
     left untouched (rows preserved, doctor unhealthy)
     instead of failing the open or losing the row. A NULL
     room_id/agent_id is not a foreign-key orphan -- the
     reference permits NULL -- so it rebuilds and the NULL
     is preserved;
   - messages.reply_to is deliberately NOT a foreign key
     (it is a same-room hint the reply-integrity guard
     neutralises, and 0 means "no parent"), so the rebuilt
     messages table declares exactly the same two
     references as members/tasks.
   A table already declaring exactly those two references
   (the fk guard's PRESENT verdict) is skipped, so the
   migration is idempotent and a current database takes no
   rebuild write on open. All rebuilds in one open share
   one transaction: foreign_keys is switched OFF before
   BEGIN IMMEDIATE (the pragma is a no-op inside a
   transaction), candidates are re-checked under the write
   lock, each rebuilt table passes foreign_key_check, the
   database passes integrity_check, and only then COMMIT;
   any failure rolls every rebuild back and the open
   fails, leaving the legacy tables exactly as found.
   foreign_keys is restored ON after the transaction on
   every path. Canonical indexes are recreated; a legacy
   table's extra hand-made indexes/triggers are not
   carried over (DROP TABLE drops them). Table and column
   names below are fixed literals, never caller input. */
typedef struct {
  const char *table;
  const char *const *columns;
  size_t column_count;
  const char *blocker_count_sql;
  const char *create_new_sql;
  const char *copy_sql;
  const char *index_sql;
} tc_fk_rebuild_spec;
static const char *const tc_members_columns[]={
  "room_id","agent_id"};
static const char *const tc_tasks_columns[]={
  "id","room_id","agent_id","task","status","created"};
static const char *const tc_messages_columns[]={
  "id","room_id","agent_id","body","created","reply_to"};
static const tc_fk_rebuild_spec tc_fk_rebuild_specs[]={
  {"members",tc_members_columns,2,
   "SELECT (SELECT COUNT(*) FROM members WHERE"
   " (room_id IS NOT NULL AND NOT EXISTS"
   "  (SELECT 1 FROM rooms WHERE rooms.id=members.room_id))"
   " OR (agent_id IS NOT NULL AND NOT EXISTS"
   "  (SELECT 1 FROM agents WHERE agents.id=members.agent_id)))"
   " + (SELECT COUNT(*) FROM (SELECT 1 FROM members"
   "    GROUP BY room_id,agent_id HAVING COUNT(*)>1))",
   "CREATE TABLE tc_fk_new_members(room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),PRIMARY KEY(room_id,agent_id))",
   "INSERT INTO tc_fk_new_members(room_id,agent_id)"
   " SELECT room_id,agent_id FROM members",
   "CREATE INDEX IF NOT EXISTS idx_members_agent ON members(agent_id)"},
  {"tasks",tc_tasks_columns,6,
   "SELECT (SELECT COUNT(*) FROM tasks WHERE"
   " (room_id IS NOT NULL AND NOT EXISTS"
   "  (SELECT 1 FROM rooms WHERE rooms.id=tasks.room_id))"
   " OR (agent_id IS NOT NULL AND NOT EXISTS"
   "  (SELECT 1 FROM agents WHERE agents.id=tasks.agent_id))"
   " OR task IS NULL OR id IS NULL)"
   " + (SELECT COUNT(*) FROM (SELECT 1 FROM tasks"
   "    GROUP BY id HAVING COUNT(*)>1))",
   "CREATE TABLE tc_fk_new_tasks(id INTEGER PRIMARY KEY,room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),task TEXT NOT NULL,status TEXT DEFAULT 'assigned',created TEXT DEFAULT CURRENT_TIMESTAMP)",
   "INSERT INTO tc_fk_new_tasks(id,room_id,agent_id,task,status,created)"
   " SELECT id,room_id,agent_id,task,status,created FROM tasks",
   "CREATE INDEX IF NOT EXISTS idx_tasks_room ON tasks(room_id,id)"},
  {"messages",tc_messages_columns,6,
   "SELECT (SELECT COUNT(*) FROM messages WHERE"
   " (room_id IS NOT NULL AND NOT EXISTS"
   "  (SELECT 1 FROM rooms WHERE rooms.id=messages.room_id))"
   " OR (agent_id IS NOT NULL AND NOT EXISTS"
   "  (SELECT 1 FROM agents WHERE agents.id=messages.agent_id))"
   " OR body IS NULL OR id IS NULL)"
   " + (SELECT COUNT(*) FROM (SELECT 1 FROM messages"
   "    GROUP BY id HAVING COUNT(*)>1))",
   "CREATE TABLE tc_fk_new_messages(id INTEGER PRIMARY KEY,room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP,reply_to INTEGER DEFAULT 0)",
   "INSERT INTO tc_fk_new_messages(id,room_id,agent_id,body,created,reply_to)"
   " SELECT id,room_id,agent_id,body,created,reply_to FROM messages",
   "CREATE INDEX IF NOT EXISTS idx_messages_room ON messages(room_id,id)"},
};
#define TC_FK_REBUILD_COUNT \
  (sizeof tc_fk_rebuild_specs/sizeof tc_fk_rebuild_specs[0])
enum tc_fk_verdict{TC_FK_SKIP=0,TC_FK_REBUILD=1,TC_FK_EXACT=2};
static int text_is(const unsigned char *text,const char *want){
  return text&&!strcmp((const char*)text,want);
}
/* Build "PRAGMA <pragma>(<table>)" into buf; table is a
   fixed literal from the spec table above. */
static int pragma_sql(char *buf,size_t size,const char *pragma,
                      const char *table){
  size_t a=strlen(pragma),b=strlen(table);
  if(8+a+1+b+2>size) return -1;
  memcpy(buf,"PRAGMA ",7);
  memcpy(buf+7,pragma,a);
  buf[7+a]='(';
  memcpy(buf+8+a,table,b);
  buf[8+a+b]=')';
  buf[9+a+b]='\0';
  return 0;
}
/* 1 when table declares exactly room_id->rooms(id) and
   agent_id->agents(id), both NO ACTION/NONE -- the fk
   guard's PRESENT verdict, mirrored here because db.c is
   linked into binaries that do not link fk_guard.c.
   0 otherwise, -1 on query failure. */
static int fk_references_exact(sqlite3 *db,const char *table){
  char sql[96];
  if(pragma_sql(sql,sizeof sql,"foreign_key_list",table)) return -1;
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) return -1;
  int seen_room=0,seen_agent=0,rows=0,rc;
  while((rc=sqlite3_step(st))==SQLITE_ROW){
    rows++;
    if(sqlite3_column_int(st,1)!=0
        ||!text_is(sqlite3_column_text(st,4),"id")
        ||!text_is(sqlite3_column_text(st,5),"NO ACTION")
        ||!text_is(sqlite3_column_text(st,6),"NO ACTION")
        ||!text_is(sqlite3_column_text(st,7),"NONE"))
      continue;
    if(text_is(sqlite3_column_text(st,2),"rooms")
        &&text_is(sqlite3_column_text(st,3),"room_id"))
      seen_room++;
    else if(text_is(sqlite3_column_text(st,2),"agents")
        &&text_is(sqlite3_column_text(st,3),"agent_id"))
      seen_agent++;
  }
  sqlite3_finalize(st);
  if(rc!=SQLITE_DONE) return -1;
  return rows==2&&seen_room==1&&seen_agent==1;
}
static int columns_exact(sqlite3 *db,
                         const tc_fk_rebuild_spec *spec){
  char sql[96];
  if(pragma_sql(sql,sizeof sql,"table_info",spec->table)) return -1;
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) return -1;
  size_t seen=0;
  int exact=1,rc;
  while((rc=sqlite3_step(st))==SQLITE_ROW){
    if(seen>=spec->column_count
        ||!text_is(sqlite3_column_text(st,1),
                   spec->columns[seen]))
      exact=0;
    seen++;
  }
  sqlite3_finalize(st);
  if(rc!=SQLITE_DONE) return -1;
  return exact&&seen==spec->column_count;
}
static int is_real_table(sqlite3 *db,const char *table){
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,
        "SELECT type FROM sqlite_master WHERE name=?1",
        -1,&st,NULL)!=SQLITE_OK) return -1;
  sqlite3_bind_text(st,1,table,-1,SQLITE_TRANSIENT);
  int rc=sqlite3_step(st);
  int real=rc==SQLITE_ROW
    &&text_is(sqlite3_column_text(st,0),"table");
  sqlite3_finalize(st);
  if(rc!=SQLITE_ROW&&rc!=SQLITE_DONE) return -1;
  return real;
}
static int blocker_count(sqlite3 *db,
                         const tc_fk_rebuild_spec *spec,
                         long long *out){
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,spec->blocker_count_sql,-1,&st,NULL)
      !=SQLITE_OK) return -1;
  int rc=sqlite3_step(st);
  if(rc==SQLITE_ROW) *out=sqlite3_column_int64(st,0);
  sqlite3_finalize(st);
  return rc==SQLITE_ROW?0:-1;
}
/* Any doubt (view, odd columns, blocker row, query failure,
   a leftover tc_fk_new_* name) means SKIP: the legacy
   table stays untouched for doctor, the open proceeds. */
static enum tc_fk_verdict fk_rebuild_verdict(
    sqlite3 *db,const tc_fk_rebuild_spec *spec){
  int exact=fk_references_exact(db,spec->table);
  if(exact==1) return TC_FK_EXACT;
  if(exact<0) return TC_FK_SKIP;
  if(is_real_table(db,spec->table)!=1) return TC_FK_SKIP;
  char scratch[32];
  size_t n=strlen(spec->table);
  if(n+11>sizeof scratch) return TC_FK_SKIP;
  memcpy(scratch,"tc_fk_new_",10);
  memcpy(scratch+10,spec->table,n+1);
  if(is_real_table(db,scratch)!=0) return TC_FK_SKIP;
  if(columns_exact(db,spec)!=1) return TC_FK_SKIP;
  long long blockers=0;
  if(blocker_count(db,spec,&blockers)||blockers>0)
    return TC_FK_SKIP;
  return TC_FK_REBUILD;
}
static int pragma_flag(sqlite3 *db,const char *pragma){
  char sql[64];
  size_t n=strlen(pragma);
  if(n+8>sizeof sql) return -1;
  memcpy(sql,"PRAGMA ",7);
  memcpy(sql+7,pragma,n+1);
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) return -1;
  int rc=sqlite3_step(st);
  int value=rc==SQLITE_ROW?sqlite3_column_int(st,0):-1;
  sqlite3_finalize(st);
  return rc==SQLITE_ROW?value:-1;
}
/* foreign_key_check scoped to one rebuilt table: a
   pre-existing violation in some other table (hand-made
   while enforcement was off) must not roll back a clean
   rebuild or brick the open; doctor reports it. */
static int fk_check_clean(sqlite3 *db,const char *table){
  char sql[96];
  if(pragma_sql(sql,sizeof sql,"foreign_key_check",table))
    return -1;
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) return -1;
  int rc=sqlite3_step(st);
  sqlite3_finalize(st);
  if(rc==SQLITE_DONE) return 0;
  return -1;
}
static int integrity_ok(sqlite3 *db){
  sqlite3_stmt *st=NULL;
  if(sqlite3_prepare_v2(db,"PRAGMA integrity_check",-1,&st,NULL)
      !=SQLITE_OK) return -1;
  int rc=sqlite3_step(st);
  int ok=rc==SQLITE_ROW
    &&text_is(sqlite3_column_text(st,0),"ok");
  if(ok) ok=sqlite3_step(st)==SQLITE_DONE;
  sqlite3_finalize(st);
  return ok?0:-1;
}
static int migrate_foreign_keys(sqlite3 *db){
  int needed=0;
  for(size_t i=0;i<TC_FK_REBUILD_COUNT;i++)
    if(fk_rebuild_verdict(db,&tc_fk_rebuild_specs[i])
        ==TC_FK_REBUILD)
      needed=1;
  if(!needed) return 0;
  if(exec_all(db,"PRAGMA foreign_keys=OFF")) return -1;
  int result=-1;
  if(pragma_flag(db,"foreign_keys")!=0) goto restore;
  if(exec_all(db,"BEGIN IMMEDIATE")) goto restore;
  {
    int rebuilt[TC_FK_REBUILD_COUNT]={0};
    int failed=0;
    for(size_t i=0;i<TC_FK_REBUILD_COUNT&&!failed;i++){
      const tc_fk_rebuild_spec *spec=&tc_fk_rebuild_specs[i];
      /* Re-check under the write lock: the pre-check ran
         without it, another writer may have landed since. */
      if(fk_rebuild_verdict(db,spec)!=TC_FK_REBUILD) continue;
      char drop_sql[64],rename_sql[96];
      size_t n=strlen(spec->table);
      memcpy(drop_sql,"DROP TABLE ",11);
      memcpy(drop_sql+11,spec->table,n+1);
      memcpy(rename_sql,"ALTER TABLE tc_fk_new_",22);
      memcpy(rename_sql+22,spec->table,n);
      memcpy(rename_sql+22+n," RENAME TO ",11);
      memcpy(rename_sql+33+n,spec->table,n+1);
      if(exec_all(db,spec->create_new_sql)
          ||exec_all(db,spec->copy_sql)
          ||exec_all(db,drop_sql)
          ||exec_all(db,rename_sql)
          ||exec_all(db,spec->index_sql))
        failed=1;
      else
        rebuilt[i]=1;
    }
    for(size_t i=0;i<TC_FK_REBUILD_COUNT&&!failed;i++)
      if(rebuilt[i]
          &&fk_check_clean(db,tc_fk_rebuild_specs[i].table))
        failed=1;
    if(!failed&&integrity_ok(db)) failed=1;
    if(failed){
      exec_all(db,"ROLLBACK");
      goto restore;
    }
    if(exec_all(db,"COMMIT")){
      exec_all(db,"ROLLBACK");
      goto restore;
    }
  }
  result=0;
restore:
  if(exec_all(db,"PRAGMA foreign_keys=ON")
      ||pragma_flag(db,"foreign_keys")!=1)
    return -1;
  return result;
}

int tc_db_open(const char *path, sqlite3 **out){
  sqlite3 *db=NULL;
  if(sqlite3_open(path,&db)!=SQLITE_OK){ *out=db; return -1; }
  *out=db;
  sqlite3_busy_timeout(db,5000);
  /* Version guard first: no journal/schema write may land on a
     database this binary does not understand. */
  long user_version=0;
  if(read_user_version(db,&user_version)) return -1;
  if(user_version<0||user_version>TC_DB_USER_VERSION) return -1;
  if(exec_all(db,
    "PRAGMA journal_mode=WAL;PRAGMA busy_timeout=5000;PRAGMA synchronous=NORMAL;PRAGMA foreign_keys=ON;"
    "CREATE TABLE IF NOT EXISTS agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS members(room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE IF NOT EXISTS tasks(id INTEGER PRIMARY KEY,room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),task TEXT NOT NULL,status TEXT DEFAULT 'assigned',created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS messages(id INTEGER PRIMARY KEY,room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE INDEX IF NOT EXISTS idx_messages_room ON messages(room_id,id);"
    "CREATE INDEX IF NOT EXISTS idx_tasks_room ON tasks(room_id,id);"
    "CREATE INDEX IF NOT EXISTS idx_members_agent ON members(agent_id);")) return -1;
  /* migration 1: messages.reply_to (old DBs) */
  sqlite3_stmt *st=NULL; int has=0;
  if(sqlite3_prepare_v2(db,"PRAGMA table_info(messages)",-1,&st,NULL)!=SQLITE_OK) return -1;
  while(sqlite3_step(st)==SQLITE_ROW){
    const unsigned char *name=sqlite3_column_text(st,1);
    if(name&&!strcmp((const char*)name,"reply_to")) has=1;
  }
  sqlite3_finalize(st);
  if(!has&&exec_all(db,"ALTER TABLE messages ADD COLUMN reply_to INTEGER DEFAULT 0")) return -1;
  /* migration 2 (db-09): rebuild legacy members/tasks/
     messages tables that lack the REFERENCES declarations
     above, when provably safe; see migrate_foreign_keys. */
  if(migrate_foreign_keys(db)) return -1;
  /* Stamp only after every migration above succeeded, and only
     when unset: a current DB takes no extra write on open, and
     a failed migration never claims the new version. */
  if(user_version==0&&exec_all(db,
    "PRAGMA user_version=" TC_DB_STR(TC_DB_USER_VERSION))) return -1;
  return 0;
}
