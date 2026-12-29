/* Facade edge guard (test-01): header_test.c pins the happy paths
 * and listing/getter contracts of include/teamchat.h, but not the
 * write-side edges a consumer hits on restart or bad input:
 * ensure idempotency (same id, first topic/role wins, no duplicate
 * rows), NULL topic/role/out_id, invalid names and post arguments
 * with no side effects, cross-room/dangling reply_to neutralised
 * to 0 through the public API (same-room reply kept), out_count
 * NULL, a since cursor past the end, and close/reopen persistence
 * with stable ids. Distinct from test-02's /api/wait edge guard. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "teamchat.h"

static int fails;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

struct got_room { char topic[64]; long n; };
static int collect_room(void *ctx, const tc_room_view *r) {
    struct got_room *g = ctx;
    snprintf(g->topic, sizeof g->topic, "%s", r->topic);
    g->n++;
    return 0;
}

struct got_agent { char role[64]; long n; };
static int collect_agent(void *ctx, const tc_agent_view *a) {
    struct got_agent *g = ctx;
    snprintf(g->role, sizeof g->role, "%s", a->role);
    g->n++;
    return 0;
}

struct got_msg { long reply_to; long n; };
static int collect_msg(void *ctx, const tc_message_view *m) {
    struct got_msg *g = ctx;
    g->reply_to = m->reply_to;
    g->n++;
    return 0;
}

struct seen_msgs { long ids[8]; long rooms[8]; long replies[8]; long n; };
static int collect_msgs(void *ctx, const tc_message_view *m) {
    struct seen_msgs *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = m->id;
        s->rooms[s->n] = m->room_id;
        s->replies[s->n] = m->reply_to;
    }
    s->n++;
    return 0;
}

struct seen_tasks { char status[16]; long n; };
static int collect_tasks(void *ctx, const tc_task_view *t) {
    struct seen_tasks *s = ctx;
    snprintf(s->status, sizeof s->status, "%s", t->status);
    s->n++;
    return 0;
}

int main(void) {
    const char *path = "/tmp/test01-facade-edge.db";
    unlink(path);
    unlink("/tmp/test01-facade-edge.db-wal");
    unlink("/tmp/test01-facade-edge.db-shm");

    tc_handle *h = 0;
    CHECK(tc_open("", &h) == TC_ERR_INVALID && h == 0);
    CHECK(tc_open(path, 0) == TC_ERR_INVALID);
    CHECK(tc_open(path, &h) == TC_OK && h != 0);
    if (!h) return 1;

    long room = 0, agent = 0;
    CHECK(tc_room_ensure(h, "edge-lab", "first topic", &room) == TC_OK && room > 0);
    CHECK(tc_agent_ensure(h, "test-01", "testing", &agent) == TC_OK && agent > 0);
    CHECK(tc_member_ensure(h, room, agent) == TC_OK);
    CHECK(tc_member_ensure(h, room, agent) == TC_OK); /* re-join is a no-op */

    /* Ensure idempotency: same name, same id, first topic/role
     * wins, and no duplicate rows appear in the totals. */
    long room_again = 0, agent_again = 0;
    CHECK(tc_room_ensure(h, "edge-lab", "second topic", &room_again) == TC_OK);
    CHECK(room_again == room);
    CHECK(tc_agent_ensure(h, "test-01", "other role", &agent_again) == TC_OK);
    CHECK(agent_again == agent);
    struct got_room gr = {{0}, 0};
    CHECK(tc_room_get(h, room, collect_room, &gr) == TC_OK && gr.n == 1);
    CHECK(strcmp(gr.topic, "first topic") == 0);
    struct got_agent ga = {{0}, 0};
    CHECK(tc_agent_get(h, agent, collect_agent, &ga) == TC_OK && ga.n == 1);
    CHECK(strcmp(ga.role, "testing") == 0);
    tc_totals tot = {-1, -1, -1, -1};
    CHECK(tc_count_totals(h, &tot) == TC_OK);
    CHECK(tot.rooms == 1 && tot.agents == 1 && tot.messages == 0 && tot.tasks == 0);

    /* NULL topic/role become "", NULL out_id is allowed. */
    CHECK(tc_room_ensure(h, "null-topic", 0, 0) == TC_OK);
    CHECK(tc_agent_ensure(h, "null-role", 0, 0) == TC_OK);
    long null_room = 0, null_agent = 0;
    CHECK(tc_room_id_of(h, "null-topic", &null_room) == TC_OK && null_room > room);
    CHECK(tc_agent_id_of(h, "null-role", &null_agent) == TC_OK && null_agent > agent);
    struct got_room gr2 = {{0}, 0};
    CHECK(tc_room_get(h, null_room, collect_room, &gr2) == TC_OK);
    CHECK(strcmp(gr2.topic, "") == 0);
    struct got_agent ga2 = {{0}, 0};
    CHECK(tc_agent_get(h, null_agent, collect_agent, &ga2) == TC_OK);
    CHECK(strcmp(ga2.role, "") == 0);

    /* Invalid names/handles are rejected, never stored. */
    long id = 0;
    CHECK(tc_room_ensure(h, "", "x", &id) == TC_ERR_INVALID);
    CHECK(tc_room_ensure(h, 0, "x", &id) == TC_ERR_INVALID);
    CHECK(tc_agent_ensure(h, "", "x", &id) == TC_ERR_INVALID);
    CHECK(tc_room_ensure(0, "edge-lab", "x", &id) == TC_ERR_INVALID);
    CHECK(tc_room_id_of(h, "edge-lab", 0) == TC_ERR_INVALID);
    CHECK(tc_agent_id_of(h, "", &id) == TC_ERR_INVALID);
    CHECK(tc_count_totals(h, &tot) == TC_OK && tot.rooms == 2 && tot.agents == 2);

    /* Post validation: bad arguments and non-members are refused
     * and leave no message behind. */
    long msg1 = 0;
    CHECK(tc_message_post(h, room, agent, "opener", 0, &msg1) == TC_OK && msg1 > 0);
    long bad = 0;
    CHECK(tc_message_post(h, room, agent, "", 0, &bad) == TC_ERR_INVALID);
    CHECK(tc_message_post(h, room, agent, 0, 0, &bad) == TC_ERR_INVALID);
    CHECK(tc_message_post(h, room, agent, "neg reply", -1, &bad) == TC_ERR_INVALID);
    CHECK(tc_message_post(h, 0, agent, "no room", 0, &bad) == TC_ERR_INVALID);
    CHECK(tc_message_post(h, room, 0, "no agent", 0, &bad) == TC_ERR_INVALID);
    CHECK(tc_message_post(0, room, agent, "no handle", 0, &bad) == TC_ERR_INVALID);
    CHECK(tc_message_post(h, room, null_agent, "not joined", 0, &bad) == TC_ERR_NOT_MEMBER);
    CHECK(tc_message_post(h, room, 999999, "ghost agent", 0, &bad) == TC_ERR_NOT_MEMBER);
    CHECK(tc_message_post(h, 999999, agent, "ghost room", 0, &bad) == TC_ERR_NOT_MEMBER);
    tc_room_counts rc = {-1, -1, -1};
    CHECK(tc_count_room(h, room, &rc) == TC_OK && rc.messages == 1);

    /* Reply integrity through the facade: a cross-room or dangling
     * parent is neutralised to 0, a same-room parent round-trips. */
    long other = 0;
    CHECK(tc_room_ensure(h, "other-lab", "elsewhere", &other) == TC_OK && other > 0);
    CHECK(tc_member_ensure(h, other, agent) == TC_OK);
    long msg_other = 0, msg_cross = 0, msg_dangling = 0, msg_reply = 0;
    CHECK(tc_message_post(h, other, agent, "elsewhere", 0, &msg_other) == TC_OK);
    CHECK(tc_message_post(h, room, agent, "cross reply", msg_other, &msg_cross) == TC_OK);
    CHECK(tc_message_post(h, room, agent, "dangling reply", 999999, &msg_dangling) == TC_OK);
    CHECK(tc_message_post(h, room, agent, "real reply", msg1, &msg_reply) == TC_OK);
    struct got_msg gm = {-1, 0};
    CHECK(tc_message_get(h, msg_cross, collect_msg, &gm) == TC_OK && gm.n == 1);
    CHECK(gm.reply_to == 0);                 /* cross-room parent dropped */
    gm.reply_to = -1; gm.n = 0;
    CHECK(tc_message_get(h, msg_dangling, collect_msg, &gm) == TC_OK && gm.n == 1);
    CHECK(gm.reply_to == 0);                 /* dangling parent dropped */
    gm.reply_to = -1; gm.n = 0;
    CHECK(tc_message_get(h, msg_reply, collect_msg, &gm) == TC_OK && gm.n == 1);
    CHECK(gm.reply_to == msg1);              /* same-room parent kept */

    /* The agent listing sees the same neutralised threading, in
     * posting order across rooms; out_count may be NULL. */
    struct seen_msgs mine = {{0}, {0}, {0}, 0};
    CHECK(tc_messages_for_agent(h, agent, 0, collect_msgs, &mine, 0) == TC_OK);
    CHECK(mine.n == 5);
    CHECK(mine.ids[0] == msg1 && mine.rooms[0] == room && mine.replies[0] == 0);
    CHECK(mine.ids[1] == msg_other && mine.rooms[1] == other && mine.replies[1] == 0);
    CHECK(mine.ids[2] == msg_cross && mine.rooms[2] == room && mine.replies[2] == 0);
    CHECK(mine.ids[3] == msg_dangling && mine.rooms[3] == room && mine.replies[3] == 0);
    CHECK(mine.ids[4] == msg_reply && mine.rooms[4] == room && mine.replies[4] == msg1);

    /* A since cursor at or past the newest message is empty. */
    struct seen_msgs tail = {{0}, {0}, {0}, 0};
    long count = -1;
    CHECK(tc_messages_since(h, room, msg_reply, 0, collect_msgs, &tail, &count) == TC_OK);
    CHECK(count == 0 && tail.n == 0);
    CHECK(tc_messages_since(h, room, 999999, 0, collect_msgs, &tail, &count) == TC_OK);
    CHECK(count == 0 && tail.n == 0);

    /* NULL status defaults to "assigned"; NULL out_id allowed;
     * an empty task is invalid and adds nothing. */
    CHECK(tc_task_add(h, room, agent, "edge task", 0, 0) == TC_OK);
    CHECK(tc_assign_task(h, room, agent, "") == TC_ERR_INVALID);
    struct seen_tasks tasks = {{0}, 0};
    CHECK(tc_tasks_in_room(h, room, 0, collect_tasks, &tasks, &count) == TC_OK);
    CHECK(count == 1 && tasks.n == 1 && strcmp(tasks.status, "assigned") == 0);

    /* Close/reopen: ids, counts and first-topic survive, and
     * re-ensuring after reopen still returns the same room. */
    tc_close(h);
    h = 0;
    CHECK(tc_open(path, &h) == TC_OK && h != 0);
    if (!h) return 1;
    long room_back = 0, agent_back = 0;
    CHECK(tc_room_id_of(h, "edge-lab", &room_back) == TC_OK && room_back == room);
    CHECK(tc_agent_id_of(h, "test-01", &agent_back) == TC_OK && agent_back == agent);
    CHECK(tc_count_totals(h, &tot) == TC_OK);
    CHECK(tot.rooms == 3 && tot.agents == 2 && tot.messages == 5 && tot.tasks == 1);
    CHECK(tc_count_room(h, room, &rc) == TC_OK && rc.messages == 4);
    long room_again2 = 0;
    CHECK(tc_room_ensure(h, "edge-lab", "third topic", &room_again2) == TC_OK);
    CHECK(room_again2 == room);
    struct got_room gr3 = {{0}, 0};
    CHECK(tc_room_get(h, room, collect_room, &gr3) == TC_OK && gr3.n == 1);
    CHECK(strcmp(gr3.topic, "first topic") == 0);
    tc_close(h);
    tc_close(0);

    if (fails) { printf("test01-facade-edge FAIL fails=%d\n", fails); return 1; }
    printf("test01-facade-edge-ok\n");
    return 0;
}
