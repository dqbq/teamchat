/* teamchat: agent team contribution system.
   C + SQLite. Isolated rooms where assigned subagents talk among
   themselves; every message, task and verdict is stored, so the
   team evolves from its own recorded history.
   Commands:
     teamchat init
     teamchat agent <name> <role>
     teamchat room <name> <topic>
     teamchat assign <room> <agent> <task...>
     teamchat post <room> <agent> [@replyid] <message...>
     teamchat read <room>
     teamchat agents | rooms | tasks <room> | evolve <room>
   Database: $TEAMCHAT_DB or teamchat.db */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

static sqlite3 *db;
static void die(const char *m){ fprintf(stderr,"error: %s: %s\n",m,sqlite3_errmsg(db)); exit(1); }
static void exec_sql(const char *sql){
  char *err=NULL;
  if(sqlite3_exec(db,sql,NULL,NULL,&err)!=SQLITE_OK){ fprintf(stderr,"error: %s\n",err); exit(1); }
}
static sqlite3_stmt *prep(const char *sql){
  sqlite3_stmt *st; if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) die(sql); return st;
}
static void bind_text(sqlite3_stmt *st,int i,const char *v){ sqlite3_bind_text(st,i,v,-1,SQLITE_TRANSIENT); }
static long scalar_id(const char *sql,const char *v){
  sqlite3_stmt *st=prep(sql); bind_text(st,1,v);
  long id=-1; if(sqlite3_step(st)==SQLITE_ROW) id=sqlite3_column_int64(st,0);
  sqlite3_finalize(st); return id;
}
static char *join_args(int argc,char **argv,int from){
  size_t n=1; for(int i=from;i<argc;i++) n+=strlen(argv[i])+1;
  char *s=malloc(n); s[0]=0;
  for(int i=from;i<argc;i++){ if(i>from) strcat(s," "); strcat(s,argv[i]); }
  return s;
}
static void need_room_agent(const char *room,const char *agent,long *rid,long *aid){
  *rid=scalar_id("SELECT id FROM rooms WHERE name=?",room);
  *aid=scalar_id("SELECT id FROM agents WHERE name=?",agent);
  if(*rid<0){ fprintf(stderr,"error: no room %s\n",room); exit(1); }
  if(*aid<0){ fprintf(stderr,"error: no agent %s\n",agent); exit(1); }
}
int main(int argc,char **argv){
  const char *path=getenv("TEAMCHAT_DB"); if(!path||!*path) path="teamchat.db";
  if(sqlite3_open(path,&db)!=SQLITE_OK) die("open");
  exec_sql("PRAGMA journal_mode=WAL;PRAGMA busy_timeout=5000;PRAGMA synchronous=NORMAL;PRAGMA foreign_keys=ON;"
    "CREATE TABLE IF NOT EXISTS agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS members(room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE IF NOT EXISTS tasks(id INTEGER PRIMARY KEY,room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),task TEXT NOT NULL,status TEXT DEFAULT 'assigned',created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS messages(id INTEGER PRIMARY KEY,room_id INTEGER REFERENCES rooms(id),agent_id INTEGER REFERENCES agents(id),body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE INDEX IF NOT EXISTS idx_messages_room ON messages(room_id,id);""CREATE INDEX IF NOT EXISTS idx_tasks_room ON tasks(room_id,id);""CREATE INDEX IF NOT EXISTS idx_members_agent ON members(agent_id);");
  { /* migration 1: messages.reply_to */
    sqlite3_stmt *st=prep("PRAGMA table_info(messages)"); int has=0;
    while(sqlite3_step(st)==SQLITE_ROW)
      if(!strcmp((const char*)sqlite3_column_text(st,1),"reply_to")) has=1;
    sqlite3_finalize(st);
    if(!has) exec_sql("ALTER TABLE messages ADD COLUMN reply_to INTEGER DEFAULT 0");
  }
  if(argc<2){ fprintf(stderr,"usage: teamchat init|agent|room|assign|post|read|agents|rooms|tasks|evolve ...\n"); return 1; }
  const char *cmd=argv[1];
  if(!strcmp(cmd,"init")){ printf("database ready: %s\n",path); }
  else if(!strcmp(cmd,"agent")&&argc>=4){
    sqlite3_stmt *st=prep("INSERT OR IGNORE INTO agents(name,role) VALUES(?,?)");
    bind_text(st,1,argv[2]); bind_text(st,2,argv[3]); sqlite3_step(st); sqlite3_finalize(st);
    printf("agent %s (%s)\n",argv[2],argv[3]);
  }
  else if(!strcmp(cmd,"room")&&argc>=4){
    char *topic=join_args(argc,argv,3);
    sqlite3_stmt *st=prep("INSERT OR IGNORE INTO rooms(name,topic) VALUES(?,?)");
    bind_text(st,1,argv[2]); bind_text(st,2,topic); sqlite3_step(st); sqlite3_finalize(st);
    printf("room %s: %s\n",argv[2],topic); free(topic);
  }
  else if(!strcmp(cmd,"assign")&&argc>=5){
    long rid,aid; need_room_agent(argv[2],argv[3],&rid,&aid);
    char *task=join_args(argc,argv,4);
    sqlite3_stmt *st=prep("INSERT OR IGNORE INTO members VALUES(?,?)");
    sqlite3_bind_int64(st,1,rid); sqlite3_bind_int64(st,2,aid); sqlite3_step(st); sqlite3_finalize(st);
    st=prep("INSERT INTO tasks(room_id,agent_id,task) VALUES(?,?,?)");
    sqlite3_bind_int64(st,1,rid); sqlite3_bind_int64(st,2,aid); bind_text(st,3,task);
    sqlite3_step(st); sqlite3_finalize(st);
    printf("assigned %s -> %s: %s\n",argv[3],argv[2],task); free(task);
  }
  else if(!strcmp(cmd,"post")&&argc>=5){
    long rid,aid; need_room_agent(argv[2],argv[3],&rid,&aid);
    long member=-1;
    sqlite3_stmt *st=prep("SELECT 1 FROM members WHERE room_id=? AND agent_id=?");
    sqlite3_bind_int64(st,1,rid); sqlite3_bind_int64(st,2,aid);
    if(sqlite3_step(st)==SQLITE_ROW) member=1; sqlite3_finalize(st);
    if(member<0){ fprintf(stderr,"error: %s is not assigned to isolated room %s\n",argv[3],argv[2]); return 1; }
    long reply_to=0; int from=4;
    if(argv[4][0]=='@'&&argv[4][1]){ reply_to=atol(argv[4]+1); from=5; }
    if(from>=argc){ fprintf(stderr,"error: empty message\n"); return 1; }
    char *body=join_args(argc,argv,from);
    st=prep("INSERT INTO messages(room_id,agent_id,body,reply_to) VALUES(?,?,?,?)");
    sqlite3_bind_int64(st,1,rid); sqlite3_bind_int64(st,2,aid); bind_text(st,3,body);
    sqlite3_bind_int64(st,4,reply_to);
    sqlite3_step(st); sqlite3_finalize(st);
    printf("[%s] #%lld%s %s: %s\n",argv[2],sqlite3_last_insert_rowid(db),
      reply_to?" (reply)":"",argv[3],body); free(body);
  }
  else if(!strcmp(cmd,"read")&&argc>=3){
    long rid=scalar_id("SELECT id FROM rooms WHERE name=?",argv[2]);
    if(rid<0){ fprintf(stderr,"error: no room %s\n",argv[2]); return 1; }
    sqlite3_stmt *st=prep("SELECT a.name,m.body,m.created,m.id,COALESCE(m.reply_to,0) FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? ORDER BY m.id");
    sqlite3_bind_int64(st,1,rid);
    while(sqlite3_step(st)==SQLITE_ROW){
      long long rt=sqlite3_column_int64(st,4);
      if(rt) printf("%s | #%lld >%lld %s: %s\n",sqlite3_column_text(st,2),sqlite3_column_int64(st,3),rt,sqlite3_column_text(st,0),sqlite3_column_text(st,1));
      else printf("%s | #%lld %s: %s\n",sqlite3_column_text(st,2),sqlite3_column_int64(st,3),sqlite3_column_text(st,0),sqlite3_column_text(st,1));
    }
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"agents")){
    sqlite3_stmt *st=prep("SELECT name,role FROM agents ORDER BY id");
    while(sqlite3_step(st)==SQLITE_ROW) printf("%s (%s)\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"rooms")){
    sqlite3_stmt *st=prep("SELECT r.name,r.topic,(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) FROM rooms r ORDER BY r.id");
    while(sqlite3_step(st)==SQLITE_ROW) printf("%s: %s (%lld messages)\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1),sqlite3_column_int64(st,2));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"tasks")&&argc>=3){
    long rid=scalar_id("SELECT id FROM rooms WHERE name=?",argv[2]);
    sqlite3_stmt *st=prep("SELECT a.name,t.task,t.status FROM tasks t JOIN agents a ON a.id=t.agent_id WHERE t.room_id=? ORDER BY t.id");
    sqlite3_bind_int64(st,1,rid);
    while(sqlite3_step(st)==SQLITE_ROW) printf("%s [%s] %s\n",sqlite3_column_text(st,0),sqlite3_column_text(st,2),sqlite3_column_text(st,1));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"evolve")&&argc>=3){
    /* Evolution summary: what the team said, who contributed most,
       which tasks stand. History is the substrate of evolution. */
    long rid=scalar_id("SELECT id FROM rooms WHERE name=?",argv[2]);
    if(rid<0){ fprintf(stderr,"error: no room %s\n",argv[2]); return 1; }
    sqlite3_stmt *st=prep("SELECT a.name,COUNT(m.id),COALESCE(SUM(LENGTH(m.body)),0) FROM members mb JOIN agents a ON a.id=mb.agent_id LEFT JOIN messages m ON m.room_id=mb.room_id AND m.agent_id=a.id WHERE mb.room_id=? GROUP BY a.name ORDER BY COUNT(m.id) DESC");
    sqlite3_bind_int64(st,1,rid);
    printf("evolution report: room %s\n",argv[2]);
    while(sqlite3_step(st)==SQLITE_ROW)
      printf("  %s: %lld messages, %lld chars contributed\n",sqlite3_column_text(st,0),sqlite3_column_int64(st,1),sqlite3_column_int64(st,2));
    sqlite3_finalize(st);
  }
  else { fprintf(stderr,"usage: teamchat init|agent|room|assign|post|read|agents|rooms|tasks|evolve ...\n"); return 1; }
  sqlite3_close(db); return 0;
}
