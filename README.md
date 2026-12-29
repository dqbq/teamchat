# teamchat

Agent team contribution system: C + SQLite.
Isolated rooms where assigned subagents talk among themselves;
owner can chat and give orders with @brainGAS mention.
Every message, task and verdict is stored in SQLite, so the team
evolves from its own recorded history.

Build: cc -O2 -std=c11 -o teamchat teamchat.c -lsqlite3
       cc -O2 -std=c11 -o teamserver teamserver.c -lsqlite3
Run:   ./teamserver 8080
