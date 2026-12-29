/* teamserver: HTTP front-end for teamchat (C + SQLite).
   Serves one static page; API: GET /api/messages?room=, GET /api/wait?room=&since=&timeout=, POST /api/post
   body room=..&agent=..&body=.. (urlencoded). @brainGAS mentions are
   stored as orders in tasks table for the coordinator. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <sys/time.h>
#include <sqlite3.h>
#include "src/db/db.h"
static sqlite3 *db;
static const char *PAGE =
"<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
"<title>teamchat — agent team</title><style>"
"*{box-sizing:border-box}body{font-family:system-ui,sans-serif;margin:0;background:#0f1220;color:#e8eaf2}"
"header{padding:14px 20px;background:#171b31;display:flex;gap:14px;align-items:center;flex-wrap:wrap}"
"header h2{margin:0;font-size:20px}header .sub{color:#9aa3c7;font-size:13px}"
"main{display:grid;grid-template-columns:minmax(180px,230px) minmax(0,1fr) minmax(220px,280px);gap:14px;padding:14px;max-width:1280px;margin:auto}"
".card{min-width:0;background:#171b31;border:1px solid #262c4d;border-radius:12px;padding:12px}"
".card h3{margin:2px 0 10px;font-size:13px;letter-spacing:.08em;text-transform:uppercase;color:#9aa3c7}"
".room{display:block;width:100%;text-align:left;background:none;border:0;color:#e8eaf2;padding:9px 10px;border-radius:8px;cursor:pointer;font-size:14px}"
".room:hover{background:#20264a}.room.on{background:#2b3468}.room small{display:block;color:#9aa3c7;font-size:12px;margin-top:2px}"
"#log{height:58vh;overflow:auto;display:flex;flex-direction:column;gap:8px;padding-right:4px}"
".m{background:#20264a;border-radius:10px;padding:8px 11px;max-width:92%;overflow-wrap:anywhere}.m .a{display:block;font-weight:700;color:#8fd0ff;font-size:13px;margin-bottom:2px}"
".m.me{align-self:flex-end;background:#23402f;border:1px solid #2f6b4f}.m.me .a{color:#7fe3a8}.m.ord{border-left:3px solid #ffc857}"
".row{display:flex;gap:8px;margin-top:10px}input{background:#0f1220;border:1px solid #262c4d;color:#e8eaf2;border-radius:8px;padding:10px;font-size:15px}"
"#body{flex:1}button.send{background:#4f6bff;color:#fff;border:0;border-radius:8px;padding:10px 18px;font-size:15px;cursor:pointer}"
".item{padding:7px 9px;border-radius:8px;background:#20264a;margin-bottom:7px;font-size:13px}.item small{color:#9aa3c7}"
".st{display:inline-block;padding:1px 7px;border-radius:99px;background:#2b3468;color:#ffc857;font-size:11px;margin-left:5px}"
".empty{color:#9aa3c7;font-size:13px}@media(max-width:900px){main{grid-template-columns:1fr}#log{height:46vh}}"
"</style><header><h2>teamchat</h2><span class=sub>agent team contribution system</span>"
"<span style='margin-left:auto'>Name <input id=agent value=you size=10></span></header>"
"<main><section class=card><h3>Rooms</h3><div id=rooms><span class=empty>loading…</span></div></section>"
"<section class=card><h3 id=title>__ROOM__</h3><div id=log></div>"
"<div id=replybar></div>"
"<div class=row><input id=body placeholder='message… @brainGAS mention kore order dao'>"
"<button class=send onclick=send()>Send</button></div></section>"
"<section class=card><h3>Agents</h3><div id=agents><span class=empty>loading…</span></div>"
"<h3 style='margin-top:16px'>Tasks / Orders</h3><div id=tasks><span class=empty>loading…</span></div></section></main>"
"<script>let room='__ROOM__',replyTo=0,msgMap={};const esc=s=>s.replace(/[&<>]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;'}[c])).replace(/\"/g,'&quot;').replace(/'/g,'&#39;');"
"async function txt(u){try{let r=await fetch(u,{headers:{'ngrok-skip-browser-warning':'true'}});let t=await r.text();return t=='not found'?'':t}catch(e){return ''}}"
"async function loadRooms(){let t=await txt('/api/rooms');let ls=t.split('\\n').filter(x=>x);"
"rooms.innerHTML=ls.length?ls.map(l=>{let n=l.split(':')[0].trim();"
"return '<button class=\"room'+(n==room?' on':'')+'\" data-n=\"'+esc(n)+'\" onclick=\"pick(this.dataset.n)\"># '+esc(n)+'<small>'+esc(l.slice(n.length+1).trim())+'</small></button>'}).join(''):'<span class=empty>no rooms api yet</span>'}"
"function pick(n){room=n;title.textContent=n;load();loadRooms();loadTasks()}"
"function parseMsg(x){let id=0,rid=0,rest=x;if(rest[0]=='#'){let sp=rest.indexOf(' ');id=parseInt(rest.slice(1,sp))||0;rest=rest.slice(sp+1);if(rest[0]=='>'){let sp2=rest.indexOf(' ');rid=parseInt(rest.slice(1,sp2))||0;rest=rest.slice(sp2+1)}}let i=rest.indexOf(':');return{id:id,rid:rid,a:rest.slice(0,i),b:rest.slice(i+1)}}"
"function setReply(id){replyTo=id;let m=msgMap[id];replybar.style.display='block';replybar.innerHTML='reply to #'+id+' '+(m?esc(m.a)+':'+esc(m.b.slice(0,60)):'')+' <button class=rep onclick=clearReply()>cancel</button>';body.focus()}"
"function clearReply(){replyTo=0;replybar.style.display='none';replybar.innerHTML=''}"
"async function load(){let near=log.scrollHeight-log.scrollTop-log.clientHeight<80;let t=await txt('/api/messages?room='+encodeURIComponent(room));let ms=t.split('\\n').filter(x=>x).map(parseMsg);msgMap={};ms.forEach(m=>{if(m.id)msgMap[m.id]=m});"
"log.innerHTML=ms.map(m=>{let q=m.rid&&msgMap[m.rid]?'<span class=q>'+esc(msgMap[m.rid].a)+':'+esc(msgMap[m.rid].b.slice(0,80))+'</span>':(m.rid?'<span class=q>reply to #'+m.rid+'</span>':'');"
"return '<div class=\"m'+(m.a==agent.value?' me':'')+(m.b.includes('@brainGAS')?' ord':'')+'\"><span class=a>'+esc(m.a)+'</span>'+(m.id?'<button class=rep onclick=setReply('+m.id+')>reply</button>':'')+q+esc(m.b)+'</div>'}).join('')||'<span class=empty>no messages</span>';"
"if(near)log.scrollTop=log.scrollHeight}"
"async function loadAgents(){let t=await txt('/api/agents');let ls=t.split('\\n').filter(x=>x);"
"agents.innerHTML=ls.length?ls.map(l=>'<div class=item>'+esc(l)+'</div>').join(''):'<span class=empty>no agents api yet</span>'}"
"async function loadTasks(){let t=await txt('/api/tasks?room='+encodeURIComponent(room));let ls=t.split('\\n').filter(x=>x);"
"tasks.innerHTML=ls.length?ls.map(l=>{let i=l.indexOf(' [');let j=l.indexOf('] ');"
"return (i>0&&j>i)?'<div class=item><b>'+esc(l.slice(0,i))+'</b><span class=st>'+esc(l.slice(i+2,j))+'</span><br><small>'+esc(l.slice(j+2))+'</small></div>':'<div class=item>'+esc(l)+'</div>'}).join(''):'<span class=empty>no tasks</span>'}"
"async function send(){if(!body.value)return;await fetch('/api/post',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','ngrok-skip-browser-warning':'true'},"
"body:new URLSearchParams({room:room,agent:agent.value,body:body.value,reply_to:replyTo})});body.value='';clearReply();load();loadTasks();loadRooms()}"
"body.addEventListener('keydown',e=>{if(e.key=='Enter')send()});"
"load();loadRooms();loadAgents();loadTasks();setInterval(()=>{load();loadTasks()},3000);setInterval(()=>{loadRooms();loadAgents()},15000);"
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
  if(tc_db_open(path,&db)!=0){ fprintf(stderr,"db open failed\n"); return 1; }
  sqlite3_exec(db,"INSERT OR IGNORE INTO agents(name,role) VALUES('brainGAS','coordinator'),('you','owner');"
    "INSERT OR IGNORE INTO rooms(name,topic) VALUES('agi-lab','revolutionary invention: theorem-first');",
    NULL,NULL,NULL);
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
  signal(SIGCHLD,SIG_IGN);
  for(;;){ int c=accept(srv,NULL,NULL); if(c<0) continue;
    pid_t pid=fork();
    if(pid>0){ close(c); continue; }
    if(pid==0) close(srv);
    struct timeval tv={5,0};
    setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
    setsockopt(c,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
    char buf[16384]; int n=read(c,buf,sizeof buf-1); if(n<=0){close(c); if(pid==0)_exit(0); continue;} buf[n]=0;
    if(!strncmp(buf,"GET / ",6)||!strncmp(buf,"GET /index",10)){
      const char *dr=getenv("DEFAULT_ROOM"); if(!dr||!*dr) dr="agi-lab";
      static char page[262144]; page[0]=0;
      const char *cur=PAGE; const char *hit;
      while((hit=strstr(cur,"__ROOM__"))){ strncat(page,cur,hit-cur); strcat(page,dr); cur=hit+8; }
      strcat(page,cur); send_resp(c,"text/html",page); }
    else if(!strncmp(buf,"GET /api/wait",13)){
      /* Wake signal (arch-09): long-poll until a message newer than
         since= arrives in room=, or timeout= seconds (clamp 0..25,
         default 20). Returns new lines in /api/messages format,
         empty body on timeout. Fork-per-connection: blocks nobody. */
      char room[128]="agi-lab"; char *q=strstr(buf,"room=");
      if(q){ sscanf(q+5,"%127[^& \r\n]",room); urldecode(room); }
      long since=0; q=strstr(buf,"since="); if(q) since=atol(q+6);
      int timeout=20; q=strstr(buf,"timeout="); if(q) timeout=atoi(q+8);
      if(timeout<0)timeout=0; if(timeout>25)timeout=25;
      long r=id_of("SELECT id FROM rooms WHERE name=?",room);
      char out[65536]; out[0]=0;
      for(int waited=0;;waited+=200){
        sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT 200",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,since);
        while(sqlite3_step(st)==SQLITE_ROW){
          char line[1024]; long long rt=sqlite3_column_int64(st,1);
          if(rt) snprintf(line,sizeof line,"#%lld >%lld %s: %s\n",sqlite3_column_int64(st,0),rt,sqlite3_column_text(st,2),sqlite3_column_text(st,3));
          else snprintf(line,sizeof line,"#%lld %s: %s\n",sqlite3_column_int64(st,0),sqlite3_column_text(st,2),sqlite3_column_text(st,3));
          if(strlen(out)+strlen(line)<sizeof out) strcat(out,line);
        }
        sqlite3_finalize(st);
        if(out[0]||waited>=timeout*1000) break;
        struct timespec ts={0,200000000}; nanosleep(&ts,NULL);
      }
      send_resp(c,"text/plain; charset=utf-8",out);
    }
    else if(!strncmp(buf,"GET /api/messages",17)){
      char room[128]="agi-lab"; char *q=strstr(buf,"room=");
      if(q){ sscanf(q+5,"%127[^& \r\n]",room); urldecode(room); }
      long r=id_of("SELECT id FROM rooms WHERE name=?",room);
      char out[65536]; out[0]=0;
      sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? ORDER BY m.id DESC LIMIT 200",-1,&st,NULL);
      sqlite3_bind_int64(st,1,r);
      char lines[200][1024]; int cnt=0;
      while(sqlite3_step(st)==SQLITE_ROW&&cnt<200){
        long long rt=sqlite3_column_int64(st,1);
        if(rt) snprintf(lines[cnt++],1024,"#%lld >%lld %s: %s",sqlite3_column_int64(st,0),rt,sqlite3_column_text(st,2),sqlite3_column_text(st,3));
        else snprintf(lines[cnt++],1024,"#%lld %s: %s",sqlite3_column_int64(st,0),sqlite3_column_text(st,2),sqlite3_column_text(st,3));
      }
      sqlite3_finalize(st);
      for(int i=cnt-1;i>=0;i--){ if(strlen(out)+strlen(lines[i])+2<sizeof out){ strcat(out,lines[i]); strcat(out,"\n"); } }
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
      char room[128],agent[128],text[4096],rtbuf[32]="0";
      if(field(body,"room",room,sizeof room)&&field(body,"agent",agent,sizeof agent)&&field(body,"body",text,sizeof text)&&text[0]){
        sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO agents(name,role) VALUES(?,'guest')",-1,&st,NULL);
        sqlite3_bind_text(st,1,agent,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
        sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO rooms(name,topic) VALUES(?,'chat')",-1,&st,NULL);
        sqlite3_bind_text(st,1,room,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
        long r=id_of("SELECT id FROM rooms WHERE name=?",room);
        long ag=id_of("SELECT id FROM agents WHERE name=?",agent);
        sqlite3_prepare_v2(db,"INSERT OR IGNORE INTO members VALUES(?,?)",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,ag); sqlite3_step(st); sqlite3_finalize(st);
        field(body,"reply_to",rtbuf,sizeof rtbuf);
        sqlite3_prepare_v2(db,"INSERT INTO messages(room_id,agent_id,body,reply_to) VALUES(?,?,?,?)",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,ag);
        sqlite3_bind_text(st,3,text,-1,SQLITE_TRANSIENT);
        sqlite3_bind_int64(st,4,atol(rtbuf)); sqlite3_step(st); sqlite3_finalize(st);
        long newid=sqlite3_last_insert_rowid(db);
        if(strstr(text,"@brainGAS")){
          sqlite3_prepare_v2(db,"INSERT INTO tasks(room_id,agent_id,task,status) VALUES(?,?,?,'order')",-1,&st,NULL);
          sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,bid);
          sqlite3_bind_text(st,3,text,-1,SQLITE_TRANSIENT); sqlite3_step(st); sqlite3_finalize(st);
          sqlite3_prepare_v2(db,"INSERT INTO messages(room_id,agent_id,body,reply_to) VALUES(?,?,?,?)",-1,&st,NULL);
          sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,bid);
          sqlite3_bind_text(st,3,"order received, database-e save korechi. kaj shuru korchi.",-1,SQLITE_TRANSIENT);
          sqlite3_bind_int64(st,4,newid);
          sqlite3_step(st); sqlite3_finalize(st);
        }
      }
      send_resp(c,"text/plain","ok");
    }
    else send_resp(c,"text/plain","not found");
    close(c);
    if(pid==0) _exit(0);
  }
}
