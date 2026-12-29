#include "core.h"
#include "../security/reply_integrity.h"
#include <stddef.h>
static long id_of(sqlite3 *db, const char *sql, const char *v){
  sqlite3_stmt *st; long id=-1;
  if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) return -1;
  sqlite3_bind_text(st,1,v,-1,SQLITE_TRANSIENT);
  if(sqlite3_step(st)==SQLITE_ROW) id=sqlite3_column_int64(st,0);
  sqlite3_finalize(st); return id;
}
long tc_room_id(sqlite3 *db,const char *name){
  return id_of(db,"SELECT id FROM rooms WHERE name=?",name);
}
long tc_agent_id(sqlite3 *db,const char *name){
  return id_of(db,"SELECT id FROM agents WHERE name=?",name);
}
static void insert2(sqlite3 *db,const char *sql,const char *a,const char *b){
  sqlite3_stmt *st;
  if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) return;
  sqlite3_bind_text(st,1,a,-1,SQLITE_TRANSIENT);
  sqlite3_bind_text(st,2,b,-1,SQLITE_TRANSIENT);
  sqlite3_step(st); sqlite3_finalize(st);
}
long tc_ensure_agent(sqlite3 *db,const char *name,const char *role){
  insert2(db,"INSERT OR IGNORE INTO agents(name,role) VALUES(?,?)",name,role);
  return tc_agent_id(db,name);
}
long tc_ensure_room(sqlite3 *db,const char *name,const char *topic){
  insert2(db,"INSERT OR IGNORE INTO rooms(name,topic) VALUES(?,?)",name,topic);
  return tc_room_id(db,name);
}
void tc_ensure_member(sqlite3 *db,long room_id,long agent_id){
  sqlite3_stmt *st;
  if(sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO members VALUES(?,?)",-1,&st,NULL)!=SQLITE_OK) return;
  sqlite3_bind_int64(st,1,room_id); sqlite3_bind_int64(st,2,agent_id);
  sqlite3_step(st); sqlite3_finalize(st);
}
int tc_remove_member(sqlite3 *db,long room_id,long agent_id){
  sqlite3_stmt *st;
  if(sqlite3_prepare_v2(db,"DELETE FROM members WHERE room_id=? AND agent_id=?",-1,&st,NULL)!=SQLITE_OK) return 0;
  sqlite3_bind_int64(st,1,room_id); sqlite3_bind_int64(st,2,agent_id);
  int rc=sqlite3_step(st); sqlite3_finalize(st);
  return rc==SQLITE_DONE;
}
int tc_is_member(sqlite3 *db,long room_id,long agent_id){
  sqlite3_stmt *st; int found=0;
  if(sqlite3_prepare_v2(db,"SELECT 1 FROM members WHERE room_id=? AND agent_id=?",-1,&st,NULL)!=SQLITE_OK) return 0;
  sqlite3_bind_int64(st,1,room_id); sqlite3_bind_int64(st,2,agent_id);
  if(sqlite3_step(st)==SQLITE_ROW) found=1;
  sqlite3_finalize(st); return found;
}
long tc_add_task(sqlite3 *db,long room_id,long agent_id,
                 const char *task,const char *status){
  sqlite3_stmt *st;
  if(status){
    if(sqlite3_prepare_v2(db,"INSERT INTO tasks(room_id,agent_id,task,status) VALUES(?,?,?,?)",-1,&st,NULL)!=SQLITE_OK) return -1;
    sqlite3_bind_text(st,4,status,-1,SQLITE_TRANSIENT);
  } else {
    if(sqlite3_prepare_v2(db,"INSERT INTO tasks(room_id,agent_id,task) VALUES(?,?,?)",-1,&st,NULL)!=SQLITE_OK) return -1;
  }
  sqlite3_bind_int64(st,1,room_id); sqlite3_bind_int64(st,2,agent_id);
  sqlite3_bind_text(st,3,task,-1,SQLITE_TRANSIENT);
  sqlite3_step(st); sqlite3_finalize(st);
  return sqlite3_last_insert_rowid(db);
}
void tc_assign(sqlite3 *db,long room_id,long agent_id,const char *task){
  tc_ensure_member(db,room_id,agent_id);
  tc_add_task(db,room_id,agent_id,task,NULL);
}
long tc_post(sqlite3 *db,long room_id,long agent_id,
             const char *body,long reply_to){
  sqlite3_stmt *st;
  /* security-02: a reply parent must exist in this same room;
     cross-room/dangling/negative links are neutralised to 0
     here, the single write path, so CLI/HTTP/public API agree. */
  reply_to=tc_security_reply_sanitise(db,room_id,reply_to);
  if(sqlite3_prepare_v2(db,"INSERT INTO messages(room_id,agent_id,body,reply_to) VALUES(?,?,?,?)",-1,&st,NULL)!=SQLITE_OK) return -1;
  sqlite3_bind_int64(st,1,room_id); sqlite3_bind_int64(st,2,agent_id);
  sqlite3_bind_text(st,3,body,-1,SQLITE_TRANSIENT);
  sqlite3_bind_int64(st,4,reply_to);
  int rc=sqlite3_step(st); sqlite3_finalize(st);
  /* security-01: a failed insert must not report the previous
     rowid as success -- callers answer ok only on a real row. */
  if(rc!=SQLITE_DONE) return -1;
  return sqlite3_last_insert_rowid(db);
}
