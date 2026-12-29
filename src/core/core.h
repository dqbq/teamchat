/* core module: teamchat domain logic (rooms/agents/tasks/messages).
   Single truth for domain writes + id lookups; CLI and HTTP api only
   parse/format. Depends on db module storage (sqlite3 handle).
   Step-2 of owner #60 library refactor: move-only, no behaviour change. */
#ifndef TEAMCHAT_CORE_H
#define TEAMCHAT_CORE_H
#include <sqlite3.h>
/* Id lookups: -1 when absent. */
long tc_room_id(sqlite3 *db, const char *name);
long tc_agent_id(sqlite3 *db, const char *name);
/* Ensure rows exist (INSERT OR IGNORE), return id (or -1). */
long tc_ensure_agent(sqlite3 *db, const char *name, const char *role);
long tc_ensure_room(sqlite3 *db, const char *name, const char *topic);
void tc_ensure_member(sqlite3 *db, long room_id, long agent_id);
int tc_is_member(sqlite3 *db, long room_id, long agent_id);
/* Remove membership row only; 1 when the delete ran (whether or
   not a row existed), 0 on storage failure. */
int tc_remove_member(sqlite3 *db, long room_id, long agent_id);
/* Assign: membership + task row (default status). */
void tc_assign(sqlite3 *db, long room_id, long agent_id, const char *task);
/* Task with explicit status (e.g. owner order). Returns task id. */
long tc_add_task(sqlite3 *db, long room_id, long agent_id,
                 const char *task, const char *status);
/* Post message, returns message id. reply_to 0 = not a reply;
   a reply_to naming a message outside room_id (or none) is
   neutralised to 0 by src/security/reply_integrity.
   Membership/isolation check is caller's domain decision
   (CLI enforces, server auto-joins guest) via tc_is_member. */
long tc_post(sqlite3 *db, long room_id, long agent_id,
             const char *body, long reply_to);
#endif
