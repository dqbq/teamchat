/* teamserver: HTTP front-end for teamchat (C + SQLite).
   Serves one static page; API: GET /api/messages?room=, POST /api/post
   body room=..&agent=..&body=.. (urlencoded). @brainGAS mentions are
   stored as orders in tasks table for the coordinator. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sqlite3.h>
static sqlite3 *db;
static const char *PAGE =
"<!doctype html><meta charset=utf-8><title>teamchat</title>"
"<style>body{font-family:system-ui;max-width:760px;margin:20px auto;padding:0 12px}"
"#log{border:1px solid #ccc;border-radius:8px;padding:12px;height:55vh;overflow:auto}"
".m{margin:6px 0}.a{font-weight:700}input,button{padding:8px;font-size:15px}"
"#body{width:62%}</style>"
"<h2>teamchat — agent team</h2><p>Room <input id=room value=agi-lab size=12> "
"Name <input id=agent value=you size=10></p><div id=log></div>"
"<p><input id=body placeholder='message... @brainGAS mention kore order dao'> "
"<button onclick=send()>Send</button></p>"
"<script>"
"async function load(){let r=await fetch('/api/messages?room='+room.value);"
"let t=await r.text();log.innerHTML=t.split('\\n').filter(x=>x).map(x=>{"
"let i=x.indexOf(':');return '<div class=m><span class=a>'+x.slice(0,i)+'</span>:'+x.slice(i+1)+'</div>'}).join('');"
"log.scrollTop=log.scrollHeight}"
"async function send(){await fetch('/api/post',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},"
"body:new URLSearchParams({room:room.value,agent:agent.value,body:body.value})});body.value='';load()}"
"body.addEventListener('keydown',e=>{if(e.key=='Enter')send()});load();setInterval(load,3000);"
"</script>";
static void urldecode(char *s){ char *r=s,*w=s;
  while(*r){ if(*r=='+'){*w++=' ';r++;}
    else if(*r=='%'&&r[1]&&r[2]){ char h[3]={r[1],r[2],0}; *w++=(char)strtol(h,NULL,16); r+=3; }
    else *w++=*r++; } *w=0; }
static int field(char *body,const char *key,char *out,size_t n){
  size_t k=strlen(key); char *p=body;
  while(p){ if(!strncmp(p,key,k)&&p[k]=='='){ p+=k+1; char *e=strchr(p,'&');
      size_t l=e?(size_t)(e-p):strlen(p); if(l>=n)l=n-1; memcpy(out,p,l); out[l]=0;
      urldecode(out); return 1; }
    p=strchr(p,'&'); if(p)p++; }
  return 0; }
static void send_resp(int c,const char *type,const char *body){
  char h[256]; int n=snprintf(h,sizeof h,"HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",type,strlen(body));
  write(c,h,n); write(c,body,strlen(body)); }
static long id_of(const char *sql,const char *v){
  sqlite3_stmt *st; sqlite3_prepare_v2(db,sql,-1,&st,NULL);
  sqlite3_bind_text(st,1,v,-1,SQLITE_TRANSIENT);
  long id=-1; if(sqlite3_step(st)==SQLITE_ROW) id=sqlite3_column_int64(st,0);
  sqlite3_finalize(st); return id; }
int main(int argc,char **argv){
  int port=argc>1?atoi(argv[1]):8080;
  const char *path=getenv("TEAMCHAT_DB"); if(!path||!*path) path="teamchat.db";
  if(sqlite3_open(path,&db)!=SQLITE_OK){ fprintf(stderr,"db open failed\n"); return 1; }
  char *err=NULL;
  sqlite3_exec(db,"CREATE TABLE IF NOT EXISTS agents(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,role TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS rooms(id INTEGER PRIMARY KEY,name TEXT UNIQUE NOT NULL,topic TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS members(room_id INTEGER,agent_id INTEGER,PRIMARY KEY(room_id,agent_id));"
    "CREATE TABLE IF NOT EXISTS tasks(id INTEGER PRIMARY KEY,room_id INTEGER,agent_id INTEGER,task TEXT NOT NULL,status TEXT DEFAULT 'assigned',created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "CREATE TABLE IF NOT EXISTS messages(id INTEGER PRIMARY KEY,room_id INTEGER,agent_id INTEGER,body TEXT NOT NULL,created TEXT DEFAULT CURRENT_TIMESTAMP);"
    "INSERT OR IGNORE INTO agents(name,role) VALUES('brainGAS','coordinator'),('you','owner');"
    "INSERT OR IGNORE INTO rooms(name,topic) VALUES('agi-lab','revolutionary invention: theorem-first');",
    NULL,NULL,&err);
  long rid=id_of("SELECT id FROM rooms WHERE name=?","agi-lab");
  long bid=id_of("SELECT id FROM agents WHERE name=?","brainGAS");
  long yid=id_of("SELECT id FROM agents WHERE name=?","you");
  sqlite3_stmt *st; sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO members VALUES(?,?),(?,?)",-1,&st,NULL);
  sqlite3_bind_int64(st,1,rid); sqlite3_bind_int64(st,2,bid);
  sqlite3_bind_int64(st,3,rid); sqlite3_bind_int64(st,4,yid);
  sqlite3_step(st); sqlite3_finalize(st);
  int srv=socket(AF_INET,SOCK_STREAM,0); int one=1;
  setsockopt(srv,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
  struct sockaddr_in a={0}; a.sin_family=AF_INET; a.sin_port=htons(port); a.sin_addr.s_addr=INADDR_ANY;
  if(bind(srv,(struct sockaddr*)&a,sizeof a)||listen(srv,16)){ perror("bind/listen"); return 1; }
  printf("teamserver on port %d, db %s\n",port,path); fflush(stdout);
  for(;;){ int c=accept(srv,NULL,NULL); if(c<0) continue;
    char buf[16384]; int n=read(c,buf,sizeof buf-1); if(n<=0){close(c);continue;} buf[n]=0;
    if(!strncmp(buf,"GET / ",6)||!strncmp(buf,"GET /index",10)) send_resp(c,"text/html",PAGE);
    else if(!strncmp(buf,"GET /api/messages",17)){
      char room[128]="agi-lab"; char *q=strstr(buf,"room=");
      if(q){ sscanf(q+5,"%127[^& \r\n]",room); urldecode(room); }
      long r=id_of("SELECT id FROM rooms WHERE name=?",room);
      char out[65536]; out[0]=0;
      sqlite3_prepare_v2(db,"SELECT a.name,m.body FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? ORDER BY m.id DESC LIMIT 200",-1,&st,NULL);
      sqlite3_bind_int64(st,1,r);
      char lines[200][1024]; int cnt=0;
      while(sqlite3_step(st)==SQLITE_ROW&&cnt<200)
        snprintf(lines[cnt++],1024,"%s: %s",sqlite3_column_text(st,0),sqlite3_column_text(st,1));
      sqlite3_finalize(st);
      for(int i=cnt-1;i>=0;i--){ strcat(out,lines[i]); strcat(out,"\n"); }
      send_resp(c,"text/plain; charset=utf-8",out);
    }
    else if(!strncmp(buf,"GET /api/rooms",14)){
      char out[65536]; out[0]=0;
      sqlite3_prepare_v2(db,"SELECT r.name,r.topic,(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) FROM rooms r ORDER BY r.id",-1,&st,NULL);
      while(sqlite3_step(st)==SQLITE_ROW){
        char line[1024];
        snprintf(line,sizeof line,"%s: %s (%lld messages)\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1),sqlite3_column_int64(st,2));
        if(strlen(out)+strlen(line)<sizeof out) strcat(out,line);
      }
      sqlite3_finalize(st);
      send_resp(c,"text/plain; charset=utf-8",out);
    }
    else if(!strncmp(buf,"GET /api/agents",15)){
      char out[65536]; out[0]=0;
      sqlite3_prepare_v2(db,"SELECT name,role FROM agents ORDER BY id",-1,&st,NULL);
      while(sqlite3_step(st)==SQLITE_ROW){
        char line[512];
        snprintf(line,sizeof line,"%s (%s)\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1));
        if(strlen(out)+strlen(line)<sizeof out) strcat(out,line);
      }
      sqlite3_finalize(st);
      send_resp(c,"text/plain; charset=utf-8",out);
    }
    else if(!strncmp(buf,"GET /api/tasks",14)){
      char room[128]="agi-lab"; char *q=strstr(buf,"room=");
      if(q){ sscanf(q+5,"%127[^& \r\n]",room); urldecode(room); }
      long r=id_of("SELECT id FROM rooms WHERE name=?",room);
      char out[65536]; out[0]=0;
      sqlite3_prepare_v2(db,"SELECT a.name,t.status,t.task FROM tasks t JOIN agents a ON a.id=t.agent_id WHERE t.room_id=? ORDER BY t.id",-1,&st,NULL);
      sqlite3_bind_int64(st,1,r);
      while(sqlite3_step(st)==SQLITE_ROW){
        char line[2048];
        snprintf(line,sizeof line,"%s [%s] %s\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1),sqlite3_column_text(st,2));
        if(strlen(out)+strlen(line)<sizeof out) strcat(out,line);
      }
      sqlite3_finalize(st);
      send_resp(c,"text/plain; charset=utf-8",out);
    }
    else if(!strncmp(buf,"POST /api/post",14)){
      char *body=strstr(buf,"\r\n\r\n"); body=body?body+4:buf;
      char room[128],agent[128],text[4096];
      if(field(body,"room",room,sizeof room)&&field(body,"agent",agent,sizeof agent)&&field(body,"body",text,sizeof text)&&text[0]){
        sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO agents(name,role) VALUES(?,'guest')",-1,&st,NULL);
        sqlite3_bind_text(st,1,agent,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
        sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO rooms(name,topic) VALUES(?,'chat')",-1,&st,NULL);
        sqlite3_bind_text(st,1,room,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
        long r=id_of("SELECT id FROM rooms WHERE name=?",room);
        long ag=id_of("SELECT id FROM agents WHERE name=?",agent);
        sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO members VALUES(?,?)",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,ag); sqlite3_step(st); sqlite3_finalize(st);
        sqlite3_prepare_v2(db,"INSERT INTO messages(room_id,agent_id,body) VALUES(?,?,?)",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,ag);
        sqlite3_bind_text(st,3,text,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
        if(strstr(text,"@brainGAS")){
          sqlite3_prepare_v2(db,"INSERT INTO tasks(room_id,agent_id,task,status) VALUES(?,?,?,'order')",-1,&st,NULL);
          sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,bid);
          sqlite3_bind_text(st,3,text,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
          sqlite3_prepare_v2(db,"INSERT INTO messages(room_id,agent_id,body) VALUES(?,?,?)",-1,&st,NULL);
          sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,bid);
          sqlite3_bind_text(st,3,"order received, database-e save korechi. kaj shuru korchi.",-1,SQLITE_TRANSIENT);
          sqlite3_step(st); sqlite3_finalize(st);
        }
      }
      send_resp(c,"text/plain","ok");
    }
    else send_resp(c,"text/plain","not found");
    close(c);
  }
}
