#include "db.h"
#include <string.h>
static int exec_all(sqlite3 *db, const char *sql){
  char *err=NULL;
  int rc=sqlite3_exec(db,sql,NULL,NULL,&err);
  if(err) sqlite3_free(err);
  return rc==SQLITE_OK?0:-1;
}
int tc_db_open(const char *path, sqlite3 **out){
  sqlite3 *db=NULL;
  if(sqlite3_open(path,&db)!=SQLITE_OK){ *out=db; return -1; }
  *out=db;
  sqlite3_busy_timeout(db,5000);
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
  return 0;
}
