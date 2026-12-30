/* teamchat public API (owner #60: organized library/module project).
 *
 * This header is the single public face of libteamchat. Consumers
 * include only this file; internal headers (src/db/db.h, future
 * src/core/internal.h) are not exported and SQLite types never leak
 * through here. Names and values below are a public contract:
 * renaming or renumbering is a breaking (major) change.
 */
#ifndef TEAMCHAT_H
#define TEAMCHAT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Library version (semver). */
#define TC_VERSION_MAJOR 0
#define TC_VERSION_MINOR 22
#define TC_VERSION_PATCH 0
#define TC_VERSION_STRING "0.22.0"

/* Error codes returned by public functions. TC_OK is always 0. */
typedef enum tc_error {
    TC_OK = 0,
    TC_ERR_INVALID = 1,   /* bad argument (NULL, empty name, ...) */
    TC_ERR_NOT_FOUND = 2, /* room/agent/message does not exist */
    TC_ERR_NOT_MEMBER = 3,/* agent is not assigned to the room */
    TC_ERR_STORAGE = 4,   /* database open/write failure */
    TC_ERR_NOMEM = 5      /* allocation failure */
} tc_error;

/* Opaque library handle. Owns the database connection; created by
 * tc_open (core module step) and released by tc_close. Consumers
 * never see the storage type behind it. */
typedef struct tc_handle tc_handle;

/* Version string of the linked library, e.g. "0.8.0". Never NULL. */
const char *tc_version_string(void);

/* Human-readable text for an error code. Never NULL; unknown codes
 * return "unknown error". */
const char *tc_strerror(tc_error err);

/* Core public API (arch-01): domain operations on opaque handle.
 * Ids are positive on success; functions returning tc_error write
 * the id through out_id (may be NULL if caller does not need it). */
tc_error tc_open(const char *path, tc_handle **out);
void tc_close(tc_handle *h);
tc_error tc_room_ensure(tc_handle *h, const char *name, const char *topic, long *out_id);
tc_error tc_agent_ensure(tc_handle *h, const char *name, const char *role, long *out_id);
tc_error tc_room_id_of(tc_handle *h, const char *name, long *out_id);
tc_error tc_agent_id_of(tc_handle *h, const char *name, long *out_id);
tc_error tc_member_ensure(tc_handle *h, long room_id, long agent_id);
tc_error tc_assign_task(tc_handle *h, long room_id, long agent_id, const char *task);
tc_error tc_task_add(tc_handle *h, long room_id, long agent_id,
                     const char *task, const char *status, long *out_id);
tc_error tc_message_post(tc_handle *h, long room_id, long agent_id,
                         const char *body, long reply_to, long *out_id);

/* Listing (arch-01, since #514): read side of the facade. A view is
 * borrowed: its strings are valid only inside the callback, so a
 * consumer that keeps them must copy. No allocation crosses the API,
 * hence no ownership/free contract for callers to get wrong. */
typedef struct tc_message_view {
    long id;
    long room_id;
    long agent_id;
    long reply_to;          /* 0 = not a reply */
    const char *agent_name; /* borrowed, callback-scope only */
    const char *body;       /* borrowed, callback-scope only */
    const char *created;    /* borrowed, callback-scope only */
} tc_message_view;

/* Return 0 to continue, nonzero to stop iteration early (not an
 * error: tc_messages_since still returns TC_OK). */
typedef int (*tc_message_cb)(void *ctx, const tc_message_view *msg);

/* Visit messages in room_id with id > since_id, ascending by id --
 * the same cursor the plain-text API paginates on, so a caller can
 * resume from the last id it saw. limit 0 means the default (200);
 * values above 1000 are clamped to 1000. out_count (may be NULL)
 * receives how many messages were visited, including one that asked
 * to stop. Unknown room yields TC_OK with zero visited: listing an
 * empty/absent room is not a failure, matching the API handlers. */
tc_error tc_messages_since(tc_handle *h, long room_id, long since_id,
                           long limit, tc_message_cb cb, void *ctx,
                           long *out_count);

/* Task/room listing (arch-02): same borrowed-view callback pattern
 * as tc_messages_since -- strings valid only inside the callback,
 * early stop is TC_OK, limit 0 means default 200, capped at 1000,
 * out_count (may be NULL) receives how many rows were visited. */
typedef struct tc_task_view {
    long id;
    long room_id;
    long agent_id;
    const char *agent_name; /* borrowed, callback-scope only */
    const char *task;       /* borrowed, callback-scope only */
    const char *status;     /* borrowed, callback-scope only */
    const char *created;    /* borrowed, callback-scope only */
} tc_task_view;

typedef int (*tc_task_cb)(void *ctx, const tc_task_view *task);

/* Visit tasks in room_id ascending by id (assignment order).
 * Unknown room yields TC_OK with zero visited, matching
 * tc_messages_since and the API handlers. */
tc_error tc_tasks_in_room(tc_handle *h, long room_id, long limit,
                          tc_task_cb cb, void *ctx, long *out_count);

typedef struct tc_room_view {
    long id;
    const char *name;    /* borrowed, callback-scope only */
    const char *topic;   /* borrowed, callback-scope only */
    const char *created; /* borrowed, callback-scope only */
    long message_count;
} tc_room_view;

typedef int (*tc_room_cb)(void *ctx, const tc_room_view *room);

/* Visit every room ascending by id, with its message count -- the
 * data behind the plain-text room list, without its formatting. */
tc_error tc_rooms_list(tc_handle *h, long limit,
                       tc_room_cb cb, void *ctx, long *out_count);

/* Agent listing (arch-03): completes the read facade alongside
 * messages/tasks/rooms, same borrowed-view callback pattern --
 * strings valid only inside the callback, early stop is TC_OK,
 * limit 0 means default 200, capped at 1000, out_count (may be
 * NULL) receives how many rows were visited. */
typedef struct tc_agent_view {
    long id;
    const char *name;    /* borrowed, callback-scope only */
    const char *role;    /* borrowed, callback-scope only */
    const char *created; /* borrowed, callback-scope only */
    long message_count;
} tc_agent_view;

typedef int (*tc_agent_cb)(void *ctx, const tc_agent_view *agent);

/* Visit every agent ascending by id, with its message count --
 * the data behind the plain-text agent list, without formatting. */
tc_error tc_agents_list(tc_handle *h, long limit,
                        tc_agent_cb cb, void *ctx, long *out_count);

/* Members-in-room listing (arch-04): completes the read facade --
 * who is in a room, same borrowed-view callback pattern as the
 * other listings. Strings valid only inside the callback, early
 * stop is TC_OK, limit 0 means default 200, capped at 1000,
 * out_count (may be NULL) receives how many rows were visited. */
typedef struct tc_member_view {
    long room_id;
    long agent_id;
    const char *agent_name; /* borrowed, callback-scope only */
    const char *role;       /* borrowed, callback-scope only */
} tc_member_view;

typedef int (*tc_member_cb)(void *ctx, const tc_member_view *member);

/* Visit members of room_id ascending by agent id. Unknown room
 * yields TC_OK with zero visited, matching the other listings;
 * non-members never appear. */
tc_error tc_members_in_room(tc_handle *h, long room_id, long limit,
                            tc_member_cb cb, void *ctx, long *out_count);

/* Counts (arch-05): the listing-free half of the read facade --
 * how many rows, without visiting them. A caller that only needs
 * a badge/total no longer walks up to 1000 borrowed views (and
 * cannot be fooled by the listing cap into under-counting). */
typedef struct tc_room_counts {
    long messages;
    long tasks;
    long members;
} tc_room_counts;

/* Count messages/tasks/members in room_id. Unknown room yields
 * TC_OK with all-zero counts, matching the listings: counting an
 * absent room is not a failure. out must not be NULL. */
tc_error tc_count_room(tc_handle *h, long room_id, tc_room_counts *out);

typedef struct tc_totals {
    long rooms;
    long agents;
    long messages;
    long tasks;
} tc_totals;

/* Count every room/agent/message/task in the library. out must
 * not be NULL. */
tc_error tc_count_totals(tc_handle *h, tc_totals *out);

/* Single-entity getters (arch-06): the by-id half of the read
 * facade. Listing finds many, counting totals them, but a caller
 * holding one id (from tc_room_id_of / a message view) had no way
 * to fetch that row without walking a listing. Same borrowed-view
 * contract: the view strings are valid only inside the callback,
 * which is invoked exactly once on success; its return value is
 * ignored (there is nothing to stop early). Unlike the listings,
 * an absent id is TC_ERR_NOT_FOUND and the callback is not
 * invoked: asking for one named row that does not exist is a
 * failure, matching tc_room_id_of / tc_agent_id_of. */
tc_error tc_room_get(tc_handle *h, long room_id,
                     tc_room_cb cb, void *ctx);
tc_error tc_agent_get(tc_handle *h, long agent_id,
                      tc_agent_cb cb, void *ctx);
/* Task getter (arch-01): same by-id contract for tasks, reusing
 * the borrowed tc_task_view/tc_task_cb of tc_tasks_in_room -- a
 * caller holding a task id (from tc_task_add) no longer walks the
 * room listing to read that one row back. Callback exactly once
 * on success, return ignored; absent id is TC_ERR_NOT_FOUND with
 * no callback; invalid arguments are TC_ERR_INVALID. */
tc_error tc_task_get(tc_handle *h, long task_id,
                     tc_task_cb cb, void *ctx);
/* Message getter (arch-03): completes the by-id getter set
 * (room/agent/task/message), reusing the borrowed
 * tc_message_view/tc_message_cb of tc_messages_since -- a caller
 * holding a message id (from tc_message_post, a reply_to, or a
 * search hit) no longer walks a room listing to read that one
 * row back, and need not know which room it lives in. Callback
 * exactly once on success, return ignored; absent id is
 * TC_ERR_NOT_FOUND with no callback; invalid arguments are
 * TC_ERR_INVALID. */
tc_error tc_message_get(tc_handle *h, long message_id,
                        tc_message_cb cb, void *ctx);
/* Message search (arch-08): find messages in a room by literal
 * substring, reusing the borrowed tc_message_view/tc_message_cb
 * of tc_messages_since -- strings valid only inside the callback,
 * early stop is TC_OK, limit 0 means default 200, capped at 1000,
 * out_count (may be NULL) receives how many rows were visited.
 * The needle is literal text, never a pattern: '%', '_' and '\'
 * in it match only themselves. Matching is ASCII case-insensitive
 * (SQLite LIKE); non-ASCII bytes compare exactly. Ascending by id.
 * Unknown room yields TC_OK with zero visited, matching the other
 * listings; an empty/NULL needle is TC_ERR_INVALID (it would
 * match every message, which is tc_messages_since's job). */
tc_error tc_messages_search(tc_handle *h, long room_id,
                            const char *needle, long limit,
                            tc_message_cb cb, void *ctx,
                            long *out_count);
/* Room activity (arch-07): counts say how much, not how recent.
 * Same borrowed-view callback pattern as the listings -- strings
 * valid only inside the callback, early stop is TC_OK, limit 0
 * means default 200, capped at 1000, out_count (may be NULL)
 * receives how many rows were visited. */
typedef struct tc_room_activity_view {
    long room_id;
    const char *name;         /* borrowed, callback-scope only */
    long message_count;
    long last_message_id;     /* 0 = room has no messages yet */
    long last_agent_id;       /* 0 = room has no messages yet */
    const char *last_created; /* borrowed; "" when no messages */
} tc_room_activity_view;

typedef int (*tc_room_activity_cb)(void *ctx,
                                   const tc_room_activity_view *room);

/* Visit every room most-recently-active first (by newest message
 * id, which is insertion order -- created timestamps can tie at
 * one-second resolution, ids cannot). Rooms with no messages sort
 * last, ascending by room id among themselves. */
tc_error tc_rooms_by_activity(tc_handle *h, long limit,
                              tc_room_activity_cb cb, void *ctx,
                              long *out_count);

/* Rooms-for-agent listing (arch-09): the inverse of
 * tc_members_in_room -- which rooms an agent belongs to, reusing
 * the borrowed tc_room_view/tc_room_cb of tc_rooms_list (strings
 * valid only inside the callback, message_count included, early
 * stop is TC_OK, limit 0 means default 200, capped at 1000,
 * out_count (may be NULL) receives how many rows were visited).
 * Ascending by room id. Unknown agent yields TC_OK with zero
 * visited, matching the other listings; rooms the agent is not
 * a member of never appear. */
tc_error tc_rooms_for_agent(tc_handle *h, long agent_id, long limit,
                            tc_room_cb cb, void *ctx, long *out_count);

/* Tasks-for-agent listing (arch-10, arch-09 #720 proposal): the
 * agent-centric inverse of tc_tasks_in_room -- every task assigned
 * to an agent across all rooms, so a caller balancing load or
 * picking next work need not walk each room. Reuses the borrowed
 * tc_task_view/tc_task_cb of tc_tasks_in_room (strings valid only
 * inside the callback, room_id in the view says where each task
 * lives, early stop is TC_OK, limit 0 means default 200, capped
 * at 1000, out_count (may be NULL) receives how many rows were
 * visited). Ascending by task id (assignment order across rooms).
 * Unknown agent, or an agent with no tasks, yields TC_OK with zero
 * visited, matching the other listings; other agents' tasks never
 * appear. */
tc_error tc_tasks_for_agent(tc_handle *h, long agent_id, long limit,
                            tc_task_cb cb, void *ctx, long *out_count);

/* Agent counts (arch-02): the agent-side mirror of tc_count_room
 * -- how much one agent has done and where, without walking the
 * tc_tasks_for_agent / tc_rooms_for_agent listings (and without
 * their 1000-row cap under-counting a busy agent). rooms is the
 * membership count, matching tc_rooms_for_agent. Unknown agent
 * yields TC_OK with all-zero counts, matching tc_count_room and
 * the listings: counting an absent agent is not a failure.
 * out must not be NULL. */
typedef struct tc_agent_counts {
    long messages;
    long tasks;
    long rooms;
} tc_agent_counts;

tc_error tc_count_agent(tc_handle *h, long agent_id,
                        tc_agent_counts *out);

/* Messages-for-agent listing (arch-04): completes the
 * agent-centric trio -- tc_rooms_for_agent says where an agent
 * belongs and tc_tasks_for_agent what it carries, but what it
 * has said across rooms still needed a room-by-room walk of
 * tc_messages_since. Reuses the borrowed
 * tc_message_view/tc_message_cb of tc_messages_since (strings
 * valid only inside the callback, room_id in the view says
 * where each message lives, reply_to preserved, early stop is
 * TC_OK, limit 0 means default 200, capped at 1000, out_count
 * (may be NULL) receives how many rows were visited). Ascending
 * by message id (posting order across rooms). Unknown agent, or
 * an agent with no messages, yields TC_OK with zero visited,
 * matching the other listings; other agents' messages never
 * appear. */
tc_error tc_messages_for_agent(tc_handle *h, long agent_id,
                               long limit, tc_message_cb cb,
                               void *ctx, long *out_count);

/* Latest message id in a room (db-01): the poll cursor, without
 * walking tc_rooms_by_activity (every room) or tc_messages_since
 * (the rows themselves). A caller resuming a room, or checking
 * whether anything is new since the id it last saw, needs only
 * this one number -- ids are insertion order and never tie, so
 * it is also the room's newest message. Empty or unknown room
 * yields TC_OK with *out_id == 0, matching the listings and
 * tc_rooms_by_activity's last_message_id convention (0 is a
 * valid since_id for tc_messages_since). out_id must not be
 * NULL; invalid arguments are TC_ERR_INVALID. */
tc_error tc_latest_message_id(tc_handle *h, long room_id,
                              long *out_id);

/* Database integrity (db-02): the facade could read and write
 * every row but could not answer "is this database healthy, and
 * what schema is it on" -- a corrupted or pre-migration file
 * only surfaced later as scattered TC_ERR_STORAGE. This is a
 * read-only audit: it runs no writes, repairs nothing, and
 * leaves the schema cookie unchanged, so it is safe to call on
 * a live handle before trusting counts/listings from it. */
typedef struct tc_db_integrity {
    long integrity_errors; /* PRAGMA integrity_check rows other
                              than "ok"; 0 means page/B-tree
                              structure is sound (SQLite caps
                              the report, so this is a floor,
                              not an exact corruption census) */
    long fk_violations;    /* PRAGMA foreign_key_check rows; 0
                              on old databases whose tables
                              declare no foreign keys, so this
                              complements, not replaces, the
                              internal orphan audit */
    long schema_version;   /* SQLite schema cookie: changes on
                              every schema change (migration),
                              > 0 once the schema exists; use
                              it to detect a schema change, not
                              as an ordered release number */
    long user_version;     /* application version slot, stamped
                              by the migration guard on open
                              (db-02): 1 is the schema this
                              library writes; 0 on a handle
                              means a legacy/pre-versioning
                              file that has not been reopened
                              since the guard landed */
} tc_db_integrity;

/* Fill *out with the audit above. out must not be NULL and is
 * written only on TC_OK: on TC_ERR_INVALID / TC_ERR_STORAGE it
 * keeps whatever the caller put there, never stale half-results
 * presented as fresh. A database with integrity_errors > 0 is
 * still TC_OK -- the check succeeded, the verdict is in *out;
 * TC_ERR_STORAGE means the check itself could not run. */
tc_error tc_db_integrity_check(tc_handle *h, tc_db_integrity *out);

/* Orphan audit (arch-05): the internal half db-02's integrity
 * check explicitly leaves open. foreign_key_check reports
 * nothing on databases created before the tables declared
 * REFERENCES, so fk_violations == 0 can false-reassure on a
 * legacy file while rows point at rooms/agents that no longer
 * exist -- rows the JOIN-based listings then silently hide.
 * This read-only audit counts those rows directly, table by
 * table, so a caller (or a future CLI doctor) can trust a zero.
 * A NULL room_id/agent_id counts as orphaned: the schema allows
 * it, but no listing can ever show such a row. dangling_replies
 * counts messages whose reply_to names a message that does not
 * exist (reply_to == 0 is a normal opener, never counted);
 * cross_room_replies (db-12) counts messages whose reply_to
 * names an existing message in a different room -- the parent
 * exists, so it is not dangling, but the link crosses the room
 * isolation boundary the write path enforces. self_replies
 * (db-13) counts messages whose reply_to is their own id --
 * the parent exists and is in the same room, so neither count
 * above sees it, yet no write path can create it (the reply
 * target must pre-exist the row). negative_replies (db-14)
 * counts messages whose reply_to is negative -- dangling
 * requires reply_to > 0 and cross-room/self likewise never
 * see it, yet no write path can create it (tc_message_post
 * refuses reply_to < 0 and reply_integrity neutralises it).
 * future_replies (db-15) counts messages whose reply_to
 * names a later existing message (reply_to > id, parent
 * present; a missing later parent is dangling only, a
 * later cross-room parent cross-room only, db-16) in
 * the same room, so dangling/cross-room/self/
 * negative all miss it, yet no write path can create it
 * because the reply target must pre-exist the row.
 * tc_message_post already neutralises dangling/cross-room
 * replies to 0, so a nonzero count in any of the five means
 * legacy or hand-edited rows.
 * total is the sum of every field above it. */
typedef struct tc_db_orphans {
    long messages_missing_room;
    long messages_missing_agent;
    long dangling_replies;
    long tasks_missing_room;
    long tasks_missing_agent;
    long members_missing_room;
    long members_missing_agent;
    long cross_room_replies;
    long self_replies;
    long negative_replies;
    long future_replies;
    long total; /* sum of the eleven counts above */
} tc_db_orphans;

/* Fill *out with the audit above. Same contract as
 * tc_db_integrity_check: out must not be NULL and is written
 * only on TC_OK (sentinel preserved on TC_ERR_INVALID /
 * TC_ERR_STORAGE); orphans found is still TC_OK with the
 * verdict in *out, TC_ERR_STORAGE means the audit itself
 * could not run. Read-only: repairs nothing. */
tc_error tc_db_orphan_check(tc_handle *h, tc_db_orphans *out);

/* Replies to a message (arch-09): the thread-children half of
 * the read facade. tc_message_get reads one row and every view
 * carries reply_to, but "who answered this message" still needed
 * a room walk filtering reply_to by hand. Direct replies only --
 * a reply to a reply belongs to that reply's listing, not this
 * one, so a caller building a thread recurses explicitly and
 * controls its own depth. Reuses the borrowed tc_message_view /
 * tc_message_cb of tc_messages_since (strings valid only inside
 * the callback, room_id in the view says where each reply
 * lives, early stop is TC_OK, limit 0 means default 200, capped
 * at 1000, out_count (may be NULL) receives how many rows were
 * visited). Ascending by message id (posting order). A message
 * with no replies, or an absent message id, yields TC_OK with
 * zero visited, matching the other listings; invalid arguments
 * are TC_ERR_INVALID. */
tc_error tc_replies_to_message(tc_handle *h, long message_id,
                               long limit, tc_message_cb cb,
                               void *ctx, long *out_count);

/* Task status transition (arch-01): the write-side gap in the
 * task facade. tc_task_add sets a status once and tc_task_get /
 * the listings read it back, but a consumer could never move a
 * task on (assigned -> working -> done) without dropping to
 * internal SQL, so the library could start work it could not
 * finish. Status stays free-form text, exactly as tc_task_add
 * already accepts it: the vocabulary and which transitions are
 * legal are caller policy, not a library state machine, so no
 * transition is rejected here. Setting the status a task already
 * has is TC_OK (idempotent retry is safe). An absent task id is
 * TC_ERR_NOT_FOUND, matching the by-id getters; NULL/empty
 * status or a non-positive id is TC_ERR_INVALID and changes
 * nothing. Only the named task's status changes -- its room,
 * agent and text are untouched. */
tc_error tc_task_set_status(tc_handle *h, long task_id,
                            const char *status);

/* Membership point query (arch-08): tc_message_post enforces
 * membership (TC_ERR_NOT_MEMBER) and tc_members_in_room lists
 * it, but a consumer asking about one agent in one room had to
 * walk that listing -- and past its 1000-row cap the walk can
 * miss a real member and answer wrong. This asks the members
 * table directly: *out is 1 when agent_id is a member of
 * room_id, 0 when it is not. A non-member, an absent room and
 * an absent agent are all TC_OK with *out == 0, matching the
 * listings (asking about membership is not a failure; the
 * NOT_MEMBER verdict belongs to posting). out must not be
 * NULL; on TC_ERR_INVALID *out is left untouched. Read-only:
 * checking membership never creates it. */
tc_error tc_member_check(tc_handle *h, long room_id,
                         long agent_id, int *out);

/* Membership removal (arch-09): the leaving half of the
 * membership write facade. tc_member_ensure joins and
 * tc_member_check asks, but a consumer could never remove an
 * agent from a room without dropping to internal SQL. Mirror
 * of ensure, so idempotent: removing a non-member, or naming
 * an absent room/agent, is TC_OK -- the goal state "not a
 * member" already holds, matching tc_member_check answering 0
 * for the same ids. Only the members row is deleted: the
 * room, the agent, and their messages/tasks are untouched,
 * and tc_member_ensure can re-join the agent afterwards.
 * After removal tc_message_post refuses the agent with
 * TC_ERR_NOT_MEMBER, exactly as for any non-member. Invalid
 * arguments (NULL handle, non-positive id) are
 * TC_ERR_INVALID and change nothing. */
tc_error tc_member_remove(tc_handle *h, long room_id,
                          long agent_id);

#ifdef __cplusplus
}
#endif

#endif /* TEAMCHAT_H */
