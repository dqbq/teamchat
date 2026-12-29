#include "db.h"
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
  /* Stamp only after every migration above succeeded, and only
     when unset: a current DB takes no extra write on open, and
     a failed migration never claims the new version. */
  if(user_version==0&&exec_all(db,
    "PRAGMA user_version=" TC_DB_STR(TC_DB_USER_VERSION))) return -1;
  return 0;
}
