/* Public header contract test: a consumer including only
 * include/teamchat.h must compile, link against src/core, and see
 * stable version/error values. Guards the library face (owner #60). */
#include <stdio.h>
#include <string.h>
#include "teamchat.h"

struct seen { long ids[8]; long replies[8]; long n; long stop_after; };
static int collect(void *ctx, const tc_message_view *m) {
    struct seen *s = ctx;
    if (s->n < 8) { s->ids[s->n] = m->id; s->replies[s->n] = m->reply_to; }
    s->n++;
    if (!m->agent_name[0] || !m->body[0]) return 99;
    return s->stop_after && s->n >= s->stop_after;
}

struct seen_agent_messages { long ids[8]; long rooms[8]; long replies[8];
                             long n; long stop_after; };
static int collect_agent_message(void *ctx, const tc_message_view *m) {
    struct seen_agent_messages *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = m->id;
        s->rooms[s->n] = m->room_id;
        s->replies[s->n] = m->reply_to;
    }
    s->n++;
    if (!m->agent_name[0] || !m->body[0]) return 99;
    if (m->room_id <= 0 || m->agent_id <= 0) return 99;
    return s->stop_after && s->n >= s->stop_after;
}
struct seen_tasks { long ids[8]; char statuses[8][16]; long n; long stop_after; };
static int collect_task(void *ctx, const tc_task_view *t) {
    struct seen_tasks *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = t->id;
        snprintf(s->statuses[s->n], sizeof s->statuses[0], "%s", t->status);
    }
    s->n++;
    if (!t->agent_name[0] || !t->task[0] || !t->status[0]) return 99;
    return s->stop_after && s->n >= s->stop_after;
}
struct seen_task_get { long id; long room_id; long agent_id;
                       char agent_name[32]; char task[64];
                       char status[16]; long n; };
static int collect_task_get(void *ctx, const tc_task_view *t) {
    struct seen_task_get *s = ctx;
    s->id = t->id; s->room_id = t->room_id; s->agent_id = t->agent_id;
    snprintf(s->agent_name, sizeof s->agent_name, "%s", t->agent_name);
    snprintf(s->task, sizeof s->task, "%s", t->task);
    snprintf(s->status, sizeof s->status, "%s", t->status);
    s->n++;
    return 1; /* getter must ignore the return value */
}
struct seen_message_get { long id; long room_id; long agent_id;
                          long reply_to; char agent_name[32];
                          char body[64]; long n; };
static int collect_message_get(void *ctx, const tc_message_view *m) {
    struct seen_message_get *s = ctx;
    s->id = m->id; s->room_id = m->room_id; s->agent_id = m->agent_id;
    s->reply_to = m->reply_to;
    snprintf(s->agent_name, sizeof s->agent_name, "%s", m->agent_name);
    snprintf(s->body, sizeof s->body, "%s", m->body);
    s->n++;
    return 1; /* getter must ignore the return value */
}
struct seen_agent_tasks { long ids[8]; long rooms[8]; long agents[8];
                          char statuses[8][16]; long n; long stop_after; };
static int collect_agent_task(void *ctx, const tc_task_view *t) {
    struct seen_agent_tasks *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = t->id;
        s->rooms[s->n] = t->room_id;
        s->agents[s->n] = t->agent_id;
        snprintf(s->statuses[s->n], sizeof s->statuses[0], "%s", t->status);
    }
    s->n++;
    if (!t->agent_name[0] || !t->task[0] || !t->status[0]) return 99;
    if (t->room_id <= 0 || t->agent_id <= 0) return 99;
    return s->stop_after && s->n >= s->stop_after;
}
struct seen_rooms { long ids[8]; long counts[8]; char names[8][32]; long n; long stop_after; };
static int collect_room(void *ctx, const tc_room_view *r) {
    struct seen_rooms *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = r->id;
        s->counts[s->n] = r->message_count;
        snprintf(s->names[s->n], sizeof s->names[0], "%s", r->name);
    }
    s->n++;
    if (!r->name[0]) return 99;
    return s->stop_after && s->n >= s->stop_after;
}

struct seen_agents { long ids[8]; long counts[8]; char names[8][32]; char roles[8][32]; long n; long stop_after; };
static int collect_agent(void *ctx, const tc_agent_view *a) {
    struct seen_agents *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = a->id;
        s->counts[s->n] = a->message_count;
        snprintf(s->names[s->n], sizeof s->names[0], "%s", a->name);
        snprintf(s->roles[s->n], sizeof s->roles[0], "%s", a->role);
    }
    s->n++;
    if (!a->name[0]) return 99;
    return s->stop_after && s->n >= s->stop_after;
}

struct seen_members { long ids[8]; char names[8][32]; long n; long stop_after; };
static int collect_member(void *ctx, const tc_member_view *m) {
    struct seen_members *s = ctx;
    if (s->n < 8) {
        s->ids[s->n] = m->agent_id;
        snprintf(s->names[s->n], sizeof s->names[0], "%s", m->agent_name);
    }
    s->n++;
    if (!m->agent_name[0] || m->room_id <= 0) return 99;
    return s->stop_after && s->n >= s->stop_after;
}

struct seen_activity { long rooms[8]; long lasts[8]; long agents[8];
                       long counts[8]; long created_set[8];
                       long n; long stop_after; };
static int collect_activity(void *ctx, const tc_room_activity_view *r) {
    struct seen_activity *s = ctx;
    if (s->n < 8) {
        s->rooms[s->n] = r->room_id;
        s->lasts[s->n] = r->last_message_id;
        s->agents[s->n] = r->last_agent_id;
        s->counts[s->n] = r->message_count;
        s->created_set[s->n] = r->last_created[0] != 0;
    }
    s->n++;
    if (!r->name[0]) return 99;
    return s->stop_after && s->n >= s->stop_after;
}

int main(void) {
    if (TC_OK != 0) return 1;
    if (strcmp(tc_version_string(), TC_VERSION_STRING) != 0) return 2;
    if (strcmp(tc_strerror(TC_OK), "ok") != 0) return 3;
    if (strcmp(tc_strerror(TC_ERR_NOT_MEMBER), "not a room member") != 0) return 4;
    if (strcmp(tc_strerror((tc_error)999), "unknown error") != 0) return 5;
    tc_handle *h = 0; long room = 0, agent = 0, msg = 0, id = 0;
    if (tc_open("/tmp/header-test.db", &h) != TC_OK || !h) return 6;
    if (tc_room_ensure(h, "lab", "upgrade", &room) != TC_OK || room <= 0) return 7;
    if (tc_agent_ensure(h, "arch-01", "architecture", &agent) != TC_OK || agent <= 0) return 8;
    if (tc_message_post(h, room, agent, "too soon", 0, &msg) != TC_ERR_NOT_MEMBER) return 9;
    if (tc_assign_task(h, room, agent, "core public header") != TC_OK) return 10;
    if (tc_message_post(h, room, agent, "hello library", 0, &msg) != TC_OK || msg <= 0) return 11;
    if (tc_room_id_of(h, "lab", &id) != TC_OK || id != room) return 12;
    if (tc_agent_id_of(h, "nobody", &id) != TC_ERR_NOT_FOUND) return 13;
    if (tc_open(0, &h) != TC_ERR_INVALID) return 14;
    /* Listing: second message replies to the first. */
    long msg2 = 0, count = -1;
    if (tc_message_post(h, room, agent, "second", msg, &msg2) != TC_OK || msg2 <= msg) return 15;
    struct seen all = {{0}, {0}, 0, 0};
    if (tc_messages_since(h, room, 0, 0, collect, &all, &count) != TC_OK) return 16;
    if (count != 2 || all.n != 2 || all.ids[0] != msg || all.ids[1] != msg2) return 17;
    if (all.replies[0] != 0 || all.replies[1] != msg) return 18;
    struct seen tail = {{0}, {0}, 0, 0};
    if (tc_messages_since(h, room, msg, 0, collect, &tail, &count) != TC_OK) return 19;
    if (count != 1 || tail.ids[0] != msg2) return 20; /* cursor is exclusive */
    struct seen one = {{0}, {0}, 0, 0};
    if (tc_messages_since(h, room, 0, 1, collect, &one, &count) != TC_OK) return 21;
    if (count != 1 || one.ids[0] != msg) return 22;   /* limit, oldest first */
    struct seen stop = {{0}, {0}, 0, 1};
    if (tc_messages_since(h, room, 0, 0, collect, &stop, &count) != TC_OK) return 23;
    if (count != 1 || stop.n != 1) return 24;         /* early stop, still TC_OK */
    struct seen none = {{0}, {0}, 0, 0};
    if (tc_messages_since(h, 999999, 0, 0, collect, &none, &count) != TC_OK) return 25;
    if (count != 0 || none.n != 0) return 26;         /* absent room: empty, not error */
    if (tc_messages_since(h, room, -1, 0, collect, &none, &count) != TC_ERR_INVALID) return 27;
    if (tc_messages_since(h, room, 0, -5, collect, &none, &count) != TC_ERR_INVALID) return 28;
    if (tc_messages_since(h, room, 0, 0, 0, 0, &count) != TC_ERR_INVALID) return 29;
    if (tc_messages_since(0, room, 0, 0, collect, &none, &count) != TC_ERR_INVALID) return 30;
    /* Task listing: assign_task made one, add a second with status. */
    long task2 = 0;
    if (tc_task_add(h, room, agent, "listing API", "working", &task2) != TC_OK || task2 <= 0) return 31;
    struct seen_tasks tasks = {{0}, {{0}}, 0, 0};
    if (tc_tasks_in_room(h, room, 0, collect_task, &tasks, &count) != TC_OK) return 32;
    if (count != 2 || tasks.n != 2 || tasks.ids[1] != task2) return 33;
    if (strcmp(tasks.statuses[0], "assigned") != 0) return 34;
    if (strcmp(tasks.statuses[1], "working") != 0) return 35;
    struct seen_tasks tstop = {{0}, {{0}}, 0, 1};
    if (tc_tasks_in_room(h, room, 0, collect_task, &tstop, &count) != TC_OK) return 36;
    if (count != 1 || tstop.n != 1) return 37;        /* early stop, still TC_OK */
    struct seen_tasks tnone = {{0}, {{0}}, 0, 0};
    if (tc_tasks_in_room(h, 999999, 0, collect_task, &tnone, &count) != TC_OK) return 38;
    if (count != 0 || tnone.n != 0) return 39;        /* absent room: empty */
    if (tc_tasks_in_room(h, 0, 0, collect_task, &tnone, &count) != TC_ERR_INVALID) return 40;
    if (tc_tasks_in_room(h, room, -1, collect_task, &tnone, &count) != TC_ERR_INVALID) return 41;
    if (tc_tasks_in_room(h, room, 0, 0, 0, &count) != TC_ERR_INVALID) return 42;
    if (tc_tasks_in_room(0, room, 0, collect_task, &tnone, &count) != TC_ERR_INVALID) return 43;
    /* Room listing: lab (2 messages) + a fresh empty room. */
    long room2 = 0;
    if (tc_room_ensure(h, "agi-lab", "theorem-first", &room2) != TC_OK || room2 <= room) return 44;
    struct seen_rooms rooms = {{0}, {0}, {{0}}, 0, 0};
    if (tc_rooms_list(h, 0, collect_room, &rooms, &count) != TC_OK) return 45;
    if (count != 2 || rooms.n != 2) return 46;
    if (rooms.ids[0] != room || strcmp(rooms.names[0], "lab") != 0 || rooms.counts[0] != 2) return 47;
    if (rooms.ids[1] != room2 || strcmp(rooms.names[1], "agi-lab") != 0 || rooms.counts[1] != 0) return 48;
    struct seen_rooms rone = {{0}, {0}, {{0}}, 0, 0};
    if (tc_rooms_list(h, 1, collect_room, &rone, &count) != TC_OK) return 49;
    if (count != 1 || rone.ids[0] != room) return 50;  /* limit, oldest first */
    struct seen_rooms rstop = {{0}, {0}, {{0}}, 0, 1};
    if (tc_rooms_list(h, 0, collect_room, &rstop, &count) != TC_OK) return 51;
    if (count != 1 || rstop.n != 1) return 52;         /* early stop, still TC_OK */
    if (tc_rooms_list(h, -1, collect_room, &rstop, &count) != TC_ERR_INVALID) return 53;
    if (tc_rooms_list(h, 0, 0, 0, &count) != TC_ERR_INVALID) return 54;
    if (tc_rooms_list(0, 0, collect_room, &rstop, &count) != TC_ERR_INVALID) return 55;
    /* Agent listing: arch-01 (2 messages) + a fresh agent (0). */
    long agent2 = 0;
    if (tc_agent_ensure(h, "arch-03", "architecture", &agent2) != TC_OK || agent2 <= agent) return 56;
    struct seen_agents agents = {{0}, {0}, {{0}}, {{0}}, 0, 0};
    if (tc_agents_list(h, 0, collect_agent, &agents, &count) != TC_OK) return 57;
    if (count != 2 || agents.n != 2) return 58;
    if (agents.ids[0] != agent || strcmp(agents.names[0], "arch-01") != 0) return 59;
    if (strcmp(agents.roles[0], "architecture") != 0 || agents.counts[0] != 2) return 60;
    if (agents.ids[1] != agent2 || strcmp(agents.names[1], "arch-03") != 0 || agents.counts[1] != 0) return 61;
    struct seen_agents aone = {{0}, {0}, {{0}}, {{0}}, 0, 0};
    if (tc_agents_list(h, 1, collect_agent, &aone, &count) != TC_OK) return 62;
    if (count != 1 || aone.ids[0] != agent) return 63;  /* limit, oldest first */
    struct seen_agents astop = {{0}, {0}, {{0}}, {{0}}, 0, 1};
    if (tc_agents_list(h, 0, collect_agent, &astop, &count) != TC_OK) return 64;
    if (count != 1 || astop.n != 1) return 65;         /* early stop, still TC_OK */
    if (tc_agents_list(h, -1, collect_agent, &astop, &count) != TC_ERR_INVALID) return 66;
    if (tc_agents_list(h, 0, 0, 0, &count) != TC_ERR_INVALID) return 67;
    if (tc_agents_list(0, 0, collect_agent, &astop, &count) != TC_ERR_INVALID) return 68;
    /* Members-in-room: arch-01 joined lab via assign; add arch-03
     * to lab and room2. Lab lists both by agent id; room2 only
     * arch-03 (arch-01 excluded as non-member). */
    if (tc_member_ensure(h, room, agent2) != TC_OK) return 69;
    if (tc_member_ensure(h, room2, agent2) != TC_OK) return 70;
    struct seen_members mem = {{0}, {{0}}, 0, 0};
    if (tc_members_in_room(h, room, 0, collect_member, &mem, &count) != TC_OK) return 71;
    if (count != 2 || mem.n != 2) return 72;
    if (mem.ids[0] != agent || strcmp(mem.names[0], "arch-01") != 0) return 73;
    if (mem.ids[1] != agent2 || strcmp(mem.names[1], "arch-03") != 0) return 74;
    struct seen_members mem2 = {{0}, {{0}}, 0, 0};
    if (tc_members_in_room(h, room2, 0, collect_member, &mem2, &count) != TC_OK) return 75;
    if (count != 1 || mem2.ids[0] != agent2) return 76; /* non-member excluded */
    struct seen_members mstop = {{0}, {{0}}, 0, 1};
    if (tc_members_in_room(h, room, 0, collect_member, &mstop, &count) != TC_OK) return 77;
    if (count != 1 || mstop.n != 1) return 78;          /* early stop, still TC_OK */
    struct seen_members mnone = {{0}, {{0}}, 0, 0};
    if (tc_members_in_room(h, 999999, 0, collect_member, &mnone, &count) != TC_OK) return 79;
    if (count != 0 || mnone.n != 0) return 80;          /* absent room: empty */
    if (tc_members_in_room(h, 0, 0, collect_member, &mnone, &count) != TC_ERR_INVALID) return 81;
    if (tc_members_in_room(h, room, -1, collect_member, &mnone, &count) != TC_ERR_INVALID) return 82;
    if (tc_members_in_room(h, room, 0, 0, 0, &count) != TC_ERR_INVALID) return 83;
    if (tc_members_in_room(0, room, 0, collect_member, &mnone, &count) != TC_ERR_INVALID) return 84;
    /* Counts: lab has 2 messages, 2 tasks, 2 members; room2 has
     * only its 1 member. No listing walk, no cap under-count. */
    tc_room_counts rc = {-1, -1, -1};
    if (tc_count_room(h, room, &rc) != TC_OK) return 85;
    if (rc.messages != 2 || rc.tasks != 2 || rc.members != 2) return 86;
    if (tc_count_room(h, room2, &rc) != TC_OK) return 87;
    if (rc.messages != 0 || rc.tasks != 0 || rc.members != 1) return 88;
    if (tc_count_room(h, 999999, &rc) != TC_OK) return 89;
    if (rc.messages != 0 || rc.tasks != 0 || rc.members != 0) return 90; /* absent room: zeros */
    if (tc_count_room(h, 0, &rc) != TC_ERR_INVALID) return 91;
    if (tc_count_room(h, room, 0) != TC_ERR_INVALID) return 92;
    if (tc_count_room(0, room, &rc) != TC_ERR_INVALID) return 93;
    tc_totals tot = {-1, -1, -1, -1};
    if (tc_count_totals(h, &tot) != TC_OK) return 94;
    if (tot.rooms != 2 || tot.agents != 2) return 95;
    if (tot.messages != 2 || tot.tasks != 2) return 96;
    if (tc_count_totals(h, 0) != TC_ERR_INVALID) return 97;
    if (tc_count_totals(0, &tot) != TC_ERR_INVALID) return 98;
    /* Single-entity getters: by id, callback exactly once, absent
     * id is NOT_FOUND with no callback (unlike empty listings). */
    struct seen_rooms got_room = {{0}, {0}, {{0}}, 0, 0};
    if (tc_room_get(h, room, collect_room, &got_room) != TC_OK) return 99;
    if (got_room.n != 1 || got_room.ids[0] != room) return 100;
    if (strcmp(got_room.names[0], "lab") != 0 || got_room.counts[0] != 2) return 101;
    struct seen_rooms got_room2 = {{0}, {0}, {{0}}, 0, 0};
    if (tc_room_get(h, room2, collect_room, &got_room2) != TC_OK) return 102;
    if (got_room2.n != 1 || strcmp(got_room2.names[0], "agi-lab") != 0) return 103;
    if (got_room2.counts[0] != 0) return 104;
    struct seen_rooms no_room = {{0}, {0}, {{0}}, 0, 0};
    if (tc_room_get(h, 999999, collect_room, &no_room) != TC_ERR_NOT_FOUND) return 105;
    if (no_room.n != 0) return 106;                   /* callback not invoked */
    if (tc_room_get(h, 0, collect_room, &no_room) != TC_ERR_INVALID) return 107;
    if (tc_room_get(h, room, 0, 0) != TC_ERR_INVALID) return 108;
    if (tc_room_get(0, room, collect_room, &no_room) != TC_ERR_INVALID) return 109;
    struct seen_agents got_agent = {{0}, {0}, {{0}}, {{0}}, 0, 0};
    if (tc_agent_get(h, agent, collect_agent, &got_agent) != TC_OK) return 110;
    if (got_agent.n != 1 || got_agent.ids[0] != agent) return 111;
    if (strcmp(got_agent.names[0], "arch-01") != 0) return 112;
    if (strcmp(got_agent.roles[0], "architecture") != 0 || got_agent.counts[0] != 2) return 113;
    struct seen_agents got_agent2 = {{0}, {0}, {{0}}, {{0}}, 0, 0};
    if (tc_agent_get(h, agent2, collect_agent, &got_agent2) != TC_OK) return 114;
    if (got_agent2.n != 1 || strcmp(got_agent2.names[0], "arch-03") != 0) return 115;
    if (got_agent2.counts[0] != 0) return 116;
    struct seen_agents no_agent = {{0}, {0}, {{0}}, {{0}}, 0, 0};
    if (tc_agent_get(h, 999999, collect_agent, &no_agent) != TC_ERR_NOT_FOUND) return 117;
    if (no_agent.n != 0) return 118;                  /* callback not invoked */
    if (tc_agent_get(h, -1, collect_agent, &no_agent) != TC_ERR_INVALID) return 119;
    if (tc_agent_get(h, agent, 0, 0) != TC_ERR_INVALID) return 120;
    if (tc_agent_get(0, agent, collect_agent, &no_agent) != TC_ERR_INVALID) return 121;
    /* Search: literal substring in one room, borrowed views.
     * Lab bodies are "hello library" + "second"; a third message
     * carries LIKE metacharacters to prove they stay literal. */
    long msg3 = 0;
    if (tc_message_post(h, room, agent, "100% literal_a\\b", 0, &msg3) != TC_OK) return 122;
    struct seen found = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room, "library", 0, collect, &found, &count) != TC_OK) return 123;
    if (count != 1 || found.n != 1 || found.ids[0] != msg) return 124;
    struct seen upper = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room, "HELLO", 0, collect, &upper, &count) != TC_OK) return 125;
    if (count != 1 || upper.ids[0] != msg) return 126; /* ASCII case-insensitive */
    struct seen pct = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room, "%", 0, collect, &pct, &count) != TC_OK) return 127;
    if (count != 1 || pct.ids[0] != msg3) return 128;  /* % literal, not wildcard */
    struct seen under = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room, "_a\\b", 0, collect, &under, &count) != TC_OK) return 129;
    if (count != 1 || under.ids[0] != msg3) return 130; /* _ and \ literal too */
    struct seen wild = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room, "h_llo", 0, collect, &wild, &count) != TC_OK) return 131;
    if (count != 0 || wild.n != 0) return 132;          /* no pattern semantics */
    struct seen other = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room2, "hello", 0, collect, &other, &count) != TC_OK) return 133;
    if (count != 0 || other.n != 0) return 134;         /* room isolation */
    struct seen sstop = {{0}, {0}, 0, 1};
    if (tc_messages_search(h, room, "o", 0, collect, &sstop, &count) != TC_OK) return 135;
    if (count != 1 || sstop.n != 1) return 136;         /* early stop, still TC_OK */
    struct seen slim = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, room, "o", 1, collect, &slim, &count) != TC_OK) return 137;
    if (count != 1 || slim.ids[0] != msg) return 138;   /* limit, oldest first */
    struct seen snone = {{0}, {0}, 0, 0};
    if (tc_messages_search(h, 999999, "hello", 0, collect, &snone, &count) != TC_OK) return 139;
    if (count != 0 || snone.n != 0) return 140;         /* absent room: empty */
    if (tc_messages_search(h, room, "", 0, collect, &snone, &count) != TC_ERR_INVALID) return 141;
    if (tc_messages_search(h, room, 0, 0, collect, &snone, &count) != TC_ERR_INVALID) return 142;
    if (tc_messages_search(h, 0, "hello", 0, collect, &snone, &count) != TC_ERR_INVALID) return 143;
    if (tc_messages_search(h, room, "hello", -1, collect, &snone, &count) != TC_ERR_INVALID) return 144;
    if (tc_messages_search(h, room, "hello", 0, 0, 0, &count) != TC_ERR_INVALID) return 145;
    if (tc_messages_search(0, room, "hello", 0, collect, &snone, &count) != TC_ERR_INVALID) return 146;
    /* Activity: lab (3 messages after search test, newest msg3
     * by arch-01) first, empty room2 last with zero fields. */
    struct seen_activity act = {{0}, {0}, {0}, {0}, {0}, 0, 0};
    if (tc_rooms_by_activity(h, 0, collect_activity, &act, &count) != TC_OK) return 147;
    if (count != 2 || act.n != 2) return 148;
    if (act.rooms[0] != room || act.lasts[0] != msg3) return 149;
    if (act.agents[0] != agent || act.counts[0] != 3 || !act.created_set[0]) return 150;
    if (act.rooms[1] != room2 || act.lasts[1] != 0 || act.agents[1] != 0) return 151;
    if (act.counts[1] != 0 || act.created_set[1]) return 152; /* empty room: zeros */
    struct seen_activity aone2 = {{0}, {0}, {0}, {0}, {0}, 0, 0};
    if (tc_rooms_by_activity(h, 1, collect_activity, &aone2, &count) != TC_OK) return 153;
    if (count != 1 || aone2.rooms[0] != room) return 154;  /* limit, most active first */
    struct seen_activity astop2 = {{0}, {0}, {0}, {0}, {0}, 0, 1};
    if (tc_rooms_by_activity(h, 0, collect_activity, &astop2, &count) != TC_OK) return 155;
    if (count != 1 || astop2.n != 1) return 156;           /* early stop, still TC_OK */
    /* A fresh message in room2 flips the order. */
    long msg4 = 0;
    if (tc_message_post(h, room2, agent2, "wake up", 0, &msg4) != TC_OK || msg4 <= msg3) return 157;
    struct seen_activity act2 = {{0}, {0}, {0}, {0}, {0}, 0, 0};
    if (tc_rooms_by_activity(h, 0, collect_activity, &act2, &count) != TC_OK) return 158;
    if (act2.rooms[0] != room2 || act2.lasts[0] != msg4 || act2.agents[0] != agent2) return 159;
    if (act2.rooms[1] != room || act2.lasts[1] != msg3) return 160;
    if (tc_rooms_by_activity(h, -1, collect_activity, &act2, &count) != TC_ERR_INVALID) return 161;
    if (tc_rooms_by_activity(h, 0, 0, 0, &count) != TC_ERR_INVALID) return 162;
    if (tc_rooms_by_activity(0, 0, collect_activity, &act2, &count) != TC_ERR_INVALID) return 163;
    /* Rooms-for-agent: arch-03 is in lab + agi-lab, arch-01 only
     * in lab. Lab holds 3 messages, agi-lab 1 (activity msg4). */
    struct seen_rooms mine = {{0}, {0}, {{0}}, 0, 0};
    if (tc_rooms_for_agent(h, agent2, 0, collect_room, &mine, &count) != TC_OK) return 164;
    if (count != 2 || mine.n != 2) return 165;
    if (mine.ids[0] != room || strcmp(mine.names[0], "lab") != 0 || mine.counts[0] != 3) return 166;
    if (mine.ids[1] != room2 || strcmp(mine.names[1], "agi-lab") != 0 || mine.counts[1] != 1) return 167;
    struct seen_rooms only = {{0}, {0}, {{0}}, 0, 0};
    if (tc_rooms_for_agent(h, agent, 0, collect_room, &only, &count) != TC_OK) return 168;
    if (count != 1 || only.ids[0] != room) return 169;  /* non-member room excluded */
    struct seen_rooms mlim = {{0}, {0}, {{0}}, 0, 0};
    if (tc_rooms_for_agent(h, agent2, 1, collect_room, &mlim, &count) != TC_OK) return 170;
    if (count != 1 || mlim.ids[0] != room) return 171;  /* limit, oldest first */
    struct seen_rooms mstop2 = {{0}, {0}, {{0}}, 0, 1};
    if (tc_rooms_for_agent(h, agent2, 0, collect_room, &mstop2, &count) != TC_OK) return 172;
    if (count != 1 || mstop2.n != 1) return 173;        /* early stop, still TC_OK */
    struct seen_rooms mnone2 = {{0}, {0}, {{0}}, 0, 0};
    if (tc_rooms_for_agent(h, 999999, 0, collect_room, &mnone2, &count) != TC_OK) return 174;
    if (count != 0 || mnone2.n != 0) return 175;        /* absent agent: empty */
    if (tc_rooms_for_agent(h, 0, 0, collect_room, &mnone2, &count) != TC_ERR_INVALID) return 176;
    if (tc_rooms_for_agent(h, agent2, -1, collect_room, &mnone2, &count) != TC_ERR_INVALID) return 177;
    if (tc_rooms_for_agent(h, agent2, 0, 0, 0, &count) != TC_ERR_INVALID) return 178;
    if (tc_rooms_for_agent(0, agent2, 0, collect_room, &mnone2, &count) != TC_ERR_INVALID) return 179;
    /* Task getter: by id, callback exactly once (return ignored),
     * absent id is NOT_FOUND with no callback. tasks.ids[0] is the
     * assign_task row, task2 the tc_task_add row. */
    struct seen_task_get got_task = {0};
    if (tc_task_get(h, task2, collect_task_get, &got_task) != TC_OK) return 180;
    if (got_task.n != 1 || got_task.id != task2) return 181;
    if (got_task.room_id != room || got_task.agent_id != agent) return 182;
    if (strcmp(got_task.agent_name, "arch-01") != 0) return 183;
    if (strcmp(got_task.task, "listing API") != 0) return 184;
    if (strcmp(got_task.status, "working") != 0) return 185;
    struct seen_task_get got_task1 = {0};
    if (tc_task_get(h, tasks.ids[0], collect_task_get, &got_task1) != TC_OK) return 186;
    if (got_task1.n != 1 || got_task1.id != tasks.ids[0]) return 187;
    if (strcmp(got_task1.task, "core public header") != 0) return 188;
    if (strcmp(got_task1.status, "assigned") != 0) return 189;
    struct seen_task_get no_task = {0};
    if (tc_task_get(h, 999999, collect_task_get, &no_task) != TC_ERR_NOT_FOUND) return 190;
    if (no_task.n != 0) return 191;                   /* callback not invoked */
    if (tc_task_get(h, 0, collect_task_get, &no_task) != TC_ERR_INVALID) return 192;
    if (tc_task_get(h, -1, collect_task_get, &no_task) != TC_ERR_INVALID) return 193;
    if (tc_task_get(h, task2, 0, 0) != TC_ERR_INVALID) return 194;
    if (tc_task_get(0, task2, collect_task_get, &no_task) != TC_ERR_INVALID) return 195;
    /* Tasks-for-agent: arch-03 gets one task in lab and one in
     * agi-lab (member of both); the listing crosses rooms in
     * assignment order and names each task's room. Arch-01's two
     * lab tasks stay his alone -- no cross-agent leakage. */
    long task3 = 0, task4 = 0;
    if (tc_task_add(h, room, agent2, "cross room one", "working", &task3) != TC_OK || task3 <= task2) return 196;
    if (tc_task_add(h, room2, agent2, "cross room two", "assigned", &task4) != TC_OK || task4 <= task3) return 197;
    struct seen_agent_tasks mine2 = {{0}, {0}, {0}, {{0}}, 0, 0};
    if (tc_tasks_for_agent(h, agent2, 0, collect_agent_task, &mine2, &count) != TC_OK) return 198;
    if (count != 2 || mine2.n != 2) return 199;
    if (mine2.ids[0] != task3 || mine2.rooms[0] != room || mine2.agents[0] != agent2) return 200;
    if (mine2.ids[1] != task4 || mine2.rooms[1] != room2 || mine2.agents[1] != agent2) return 201;
    if (strcmp(mine2.statuses[0], "working") != 0) return 202;
    if (strcmp(mine2.statuses[1], "assigned") != 0) return 203;
    struct seen_agent_tasks his = {{0}, {0}, {0}, {{0}}, 0, 0};
    if (tc_tasks_for_agent(h, agent, 0, collect_agent_task, &his, &count) != TC_OK) return 204;
    if (count != 2 || his.n != 2 || his.ids[1] != task2) return 205; /* arch-03 tasks excluded */
    if (his.rooms[0] != room || his.rooms[1] != room) return 206;
    if (strcmp(his.statuses[0], "assigned") != 0) return 207;
    if (strcmp(his.statuses[1], "working") != 0) return 208;
    struct seen_agent_tasks tlim = {{0}, {0}, {0}, {{0}}, 0, 0};
    if (tc_tasks_for_agent(h, agent2, 1, collect_agent_task, &tlim, &count) != TC_OK) return 209;
    if (count != 1 || tlim.ids[0] != task3) return 210;  /* limit, oldest first */
    struct seen_agent_tasks tstop2 = {{0}, {0}, {0}, {{0}}, 0, 1};
    if (tc_tasks_for_agent(h, agent2, 0, collect_agent_task, &tstop2, &count) != TC_OK) return 211;
    if (count != 1 || tstop2.n != 1) return 212;         /* early stop, still TC_OK */
    long agent3 = 0;
    if (tc_agent_ensure(h, "arch-10", "architecture", &agent3) != TC_OK || agent3 <= agent2) return 213;
    struct seen_agent_tasks tnone2 = {{0}, {0}, {0}, {{0}}, 0, 0};
    if (tc_tasks_for_agent(h, agent3, 0, collect_agent_task, &tnone2, &count) != TC_OK) return 214;
    if (count != 0 || tnone2.n != 0) return 215;         /* real agent, no tasks: empty */
    if (tc_tasks_for_agent(h, 999999, 0, collect_agent_task, &tnone2, &count) != TC_OK) return 216;
    if (count != 0 || tnone2.n != 0) return 217;         /* absent agent: empty */
    if (tc_tasks_for_agent(h, 0, 0, collect_agent_task, &tnone2, &count) != TC_ERR_INVALID) return 218;
    if (tc_tasks_for_agent(h, agent2, -1, collect_agent_task, &tnone2, &count) != TC_ERR_INVALID) return 219;
    if (tc_tasks_for_agent(h, agent2, 0, 0, 0, &count) != TC_ERR_INVALID) return 220;
    if (tc_tasks_for_agent(0, agent2, 0, collect_agent_task, &tnone2, &count) != TC_ERR_INVALID) return 221;
    /* Message getter: by id without naming the room, callback
     * exactly once (return ignored), absent id is NOT_FOUND with
     * no callback. msg is the opener, msg2 its reply. */
    struct seen_message_get got_msg = {0};
    if (tc_message_get(h, msg2, collect_message_get, &got_msg) != TC_OK) return 222;
    if (got_msg.n != 1 || got_msg.id != msg2) return 223;
    if (got_msg.room_id != room || got_msg.agent_id != agent) return 224;
    if (got_msg.reply_to != msg) return 225;
    if (strcmp(got_msg.agent_name, "arch-01") != 0) return 226;
    if (strcmp(got_msg.body, "second") != 0) return 227;
    struct seen_message_get got_msg1 = {0};
    if (tc_message_get(h, msg, collect_message_get, &got_msg1) != TC_OK) return 228;
    if (got_msg1.n != 1 || got_msg1.id != msg || got_msg1.reply_to != 0) return 229;
    if (strcmp(got_msg1.body, "hello library") != 0) return 230;
    struct seen_message_get no_msg = {0};
    if (tc_message_get(h, 999999, collect_message_get, &no_msg) != TC_ERR_NOT_FOUND) return 231;
    if (no_msg.n != 0) return 232;                    /* callback not invoked */
    if (tc_message_get(h, 0, collect_message_get, &no_msg) != TC_ERR_INVALID) return 233;
    if (tc_message_get(h, -1, collect_message_get, &no_msg) != TC_ERR_INVALID) return 234;
    if (tc_message_get(h, msg, 0, 0) != TC_ERR_INVALID) return 235;
    if (tc_message_get(0, msg, collect_message_get, &no_msg) != TC_ERR_INVALID) return 236;
    /* Agent counts: arch-01 posted msg/msg2/msg3, holds 2 lab
     * tasks, member of lab only; arch-03 posted msg4, holds
     * task3/task4 across rooms, member of lab + agi-lab. */
    tc_agent_counts ac = {-1, -1, -1};
    if (tc_count_agent(h, agent, &ac) != TC_OK) return 237;
    if (ac.messages != 3 || ac.tasks != 2 || ac.rooms != 1) return 238;
    if (tc_count_agent(h, agent2, &ac) != TC_OK) return 239;
    if (ac.messages != 1 || ac.tasks != 2 || ac.rooms != 2) return 240;
    if (tc_count_agent(h, agent3, &ac) != TC_OK) return 241;
    if (ac.messages != 0 || ac.tasks != 0 || ac.rooms != 0) return 242; /* fresh agent: zeros */
    if (tc_count_agent(h, 999999, &ac) != TC_OK) return 243;
    if (ac.messages != 0 || ac.tasks != 0 || ac.rooms != 0) return 244; /* absent agent: zeros */
    if (tc_count_agent(h, 0, &ac) != TC_ERR_INVALID) return 245;
    if (tc_count_agent(h, -1, &ac) != TC_ERR_INVALID) return 246;
    if (tc_count_agent(h, agent, 0) != TC_ERR_INVALID) return 247;
    if (tc_count_agent(0, agent, &ac) != TC_ERR_INVALID) return 248;
    /* Messages-for-agent: arch-03 (member of lab + agi-lab)
     * replies in lab after msg4 in agi-lab, so his listing
     * crosses rooms in posting order and names each room.
     * Arch-01's three lab messages stay his alone. */
    long msg5 = 0;
    if (tc_message_post(h, room, agent2, "cross room reply", msg, &msg5) != TC_OK || msg5 <= msg4) return 249;
    struct seen_agent_messages said = {{0}, {0}, {0}, 0, 0};
    if (tc_messages_for_agent(h, agent2, 0, collect_agent_message, &said, &count) != TC_OK) return 250;
    if (count != 2 || said.n != 2) return 251;
    if (said.ids[0] != msg4 || said.rooms[0] != room2 || said.replies[0] != 0) return 252;
    if (said.ids[1] != msg5 || said.rooms[1] != room || said.replies[1] != msg) return 253;
    struct seen_agent_messages his_msgs = {{0}, {0}, {0}, 0, 0};
    if (tc_messages_for_agent(h, agent, 0, collect_agent_message, &his_msgs, &count) != TC_OK) return 254;
    if (count != 3 || his_msgs.n != 3) return 255;    /* arch-03 messages excluded */
    if (his_msgs.ids[0] != msg || his_msgs.ids[1] != msg2 || his_msgs.ids[2] != msg3) return 256;
    if (his_msgs.rooms[0] != room || his_msgs.rooms[2] != room) return 257;
    struct seen_agent_messages mlim2 = {{0}, {0}, {0}, 0, 0};
    if (tc_messages_for_agent(h, agent, 1, collect_agent_message, &mlim2, &count) != TC_OK) return 258;
    if (count != 1 || mlim2.ids[0] != msg) return 259; /* limit, oldest first */
    struct seen_agent_messages mstop3 = {{0}, {0}, {0}, 0, 1};
    if (tc_messages_for_agent(h, agent, 0, collect_agent_message, &mstop3, &count) != TC_OK) return 260;
    if (count != 1 || mstop3.n != 1) return 261;       /* early stop, still TC_OK */
    struct seen_agent_messages mnone3 = {{0}, {0}, {0}, 0, 0};
    if (tc_messages_for_agent(h, agent3, 0, collect_agent_message, &mnone3, &count) != TC_OK) return 262;
    if (count != 0 || mnone3.n != 0) return 263;       /* real agent, no messages: empty */
    if (tc_messages_for_agent(h, 999999, 0, collect_agent_message, &mnone3, &count) != TC_OK) return 264;
    if (count != 0 || mnone3.n != 0) return 265;       /* absent agent: empty */
    if (tc_messages_for_agent(h, 0, 0, collect_agent_message, &mnone3, &count) != TC_ERR_INVALID) return 266;
    if (tc_messages_for_agent(h, agent, -1, collect_agent_message, &mnone3, &count) != TC_ERR_INVALID) return 267;
    if (tc_messages_for_agent(h, agent, 0, 0, 0, &count) != TC_ERR_INVALID) return 268;
    if (tc_messages_for_agent(0, agent, 0, collect_agent_message, &mnone3, &count) != TC_ERR_INVALID) return 269;
    /* Latest message id: lab's newest is msg5 (cross-room reply,
     * posted after msg4), agi-lab's is msg4 -- per-room cursor,
     * not the global max. Empty/unknown room is TC_OK with 0,
     * a valid since_id; invalid arguments are TC_ERR_INVALID. */
    long latest = -1;
    if (tc_latest_message_id(h, room, &latest) != TC_OK) return 270;
    if (latest != msg5) return 271;
    if (tc_latest_message_id(h, room2, &latest) != TC_OK) return 272;
    if (latest != msg4) return 273;                /* room isolation */
    long empty_room = 0;
    if (tc_room_ensure(h, "empty-room", "no messages", &empty_room) != TC_OK) return 274;
    if (tc_latest_message_id(h, empty_room, &latest) != TC_OK) return 275;
    if (latest != 0) return 276;                   /* empty room: 0 */
    if (tc_latest_message_id(h, 999999, &latest) != TC_OK) return 277;
    if (latest != 0) return 278;                   /* absent room: 0 */
    if (tc_latest_message_id(h, 0, &latest) != TC_ERR_INVALID) return 279;
    if (tc_latest_message_id(h, -1, &latest) != TC_ERR_INVALID) return 280;
    if (tc_latest_message_id(h, room, 0) != TC_ERR_INVALID) return 281;
    if (tc_latest_message_id(0, room, &latest) != TC_ERR_INVALID) return 282;
    /* DB integrity (db-02): this database was built entirely
     * through the facade, so the audit must report a sound
     * structure, no FK violations, a live schema cookie, and
     * user_version 1 stamped by the migration guard on open
     * (db-02). A second call must agree
     * exactly -- the check is read-only, so it cannot move the
     * schema cookie it reports. */
    tc_db_integrity integ = {-1, -1, -1, -1};
    if (tc_db_integrity_check(h, &integ) != TC_OK) return 283;
    if (integ.integrity_errors != 0) return 284;
    if (integ.fk_violations != 0) return 285;
    if (integ.schema_version <= 0) return 286;
    if (integ.user_version != 1) return 287;   /* guard-stamped */
    tc_db_integrity integ2 = {-1, -1, -1, -1};
    if (tc_db_integrity_check(h, &integ2) != TC_OK) return 288;
    if (integ2.integrity_errors != integ.integrity_errors) return 289;
    if (integ2.fk_violations != integ.fk_violations) return 290;
    if (integ2.schema_version != integ.schema_version) return 291;
    if (integ2.user_version != integ.user_version) return 292;
    /* Invalid arguments leave *out untouched (sentinel kept):
     * no half-fresh verdict for the caller to misread. */
    tc_db_integrity sentinel = {7, 8, 9, 10};
    if (tc_db_integrity_check(0, &sentinel) != TC_ERR_INVALID) return 293;
    if (sentinel.integrity_errors != 7 || sentinel.fk_violations != 8) return 294;
    if (sentinel.schema_version != 9 || sentinel.user_version != 10) return 295;
    if (tc_db_integrity_check(h, 0) != TC_ERR_INVALID) return 296;
    /* Orphan audit (arch-05): every row here was written through
     * the facade (which refuses non-members and neutralises
     * dangling replies), so all eleven counts and the total must
     * be zero -- including dangling_replies, since msg2/msg5
     * reply to the existing opener msg. A second call agrees:
     * the audit is read-only. Orphaned rows cannot be created
     * through the public API, so the nonzero path is for legacy
     * or hand-edited databases; what this pins is the healthy
     * verdict and the invalid-argument contract. */
    tc_db_orphans orph = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    if (tc_db_orphan_check(h, &orph) != TC_OK) return 297;
    if (orph.messages_missing_room != 0) return 298;
    if (orph.messages_missing_agent != 0) return 299;
    if (orph.dangling_replies != 0 || orph.cross_room_replies != 0 ||
        orph.self_replies != 0 || orph.negative_replies != 0 ||
        orph.future_replies != 0) return 300;
    if (orph.tasks_missing_room != 0) return 301;
    if (orph.tasks_missing_agent != 0) return 302;
    if (orph.members_missing_room != 0) return 303;
    if (orph.members_missing_agent != 0) return 304;
    if (orph.total != 0) return 305;
    tc_db_orphans orph2 = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    if (tc_db_orphan_check(h, &orph2) != TC_OK) return 306;
    if (orph2.total != orph.total) return 307;
    if (orph2.dangling_replies != orph.dangling_replies) return 308;
    /* Invalid arguments leave *out untouched (sentinel kept),
     * matching tc_db_integrity_check. */
    tc_db_orphans osent = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 66};
    if (tc_db_orphan_check(0, &osent) != TC_ERR_INVALID) return 309;
    if (osent.messages_missing_room != 1 || osent.dangling_replies != 3) return 310;
    if (osent.members_missing_agent != 7 || osent.cross_room_replies != 8 ||
        osent.self_replies != 9 || osent.negative_replies != 10 ||
        osent.future_replies != 11 || osent.total != 66) return 311;
    if (tc_db_orphan_check(h, 0) != TC_ERR_INVALID) return 312;
    /* Replies to a message (arch-09): msg was answered directly
     * by msg2 and msg5. A nested reply to msg2 must not appear
     * in msg's listing (direct children only) but must be the
     * sole entry of msg2's. Unanswered/absent ids are TC_OK
     * with zero visited, matching the other listings. */
    long msg6 = 0;
    if (tc_message_post(h, room, agent, "nested reply", msg2, &msg6) != TC_OK || msg6 <= msg5) return 313;
    struct seen_agent_messages kids = {{0}, {0}, {0}, 0, 0};
    if (tc_replies_to_message(h, msg, 0, collect_agent_message, &kids, &count) != TC_OK) return 314;
    if (count != 2 || kids.n != 2) return 315;
    if (kids.ids[0] != msg2 || kids.ids[1] != msg5) return 316;
    if (kids.replies[0] != msg || kids.replies[1] != msg) return 317;
    if (kids.rooms[0] != room || kids.rooms[1] != room) return 318;
    struct seen_agent_messages grand = {{0}, {0}, {0}, 0, 0};
    if (tc_replies_to_message(h, msg2, 0, collect_agent_message, &grand, &count) != TC_OK) return 319;
    if (count != 1 || grand.n != 1 || grand.ids[0] != msg6) return 320;
    if (grand.replies[0] != msg2) return 321;
    struct seen_agent_messages rlim = {{0}, {0}, {0}, 0, 0};
    if (tc_replies_to_message(h, msg, 1, collect_agent_message, &rlim, &count) != TC_OK) return 322;
    if (count != 1 || rlim.ids[0] != msg2) return 323; /* limit, oldest first */
    struct seen_agent_messages repstop = {{0}, {0}, {0}, 0, 1};
    if (tc_replies_to_message(h, msg, 0, collect_agent_message, &repstop, &count) != TC_OK) return 324;
    if (count != 1 || repstop.n != 1) return 325;       /* early stop, still TC_OK */
    struct seen_agent_messages rnone = {{0}, {0}, {0}, 0, 0};
    if (tc_replies_to_message(h, msg3, 0, collect_agent_message, &rnone, &count) != TC_OK) return 326;
    if (count != 0 || rnone.n != 0) return 327;       /* unanswered: empty */
    if (tc_replies_to_message(h, 999999, 0, collect_agent_message, &rnone, &count) != TC_OK) return 328;
    if (count != 0 || rnone.n != 0) return 329;       /* absent message: empty */
    if (tc_replies_to_message(h, 0, 0, collect_agent_message, &rnone, &count) != TC_ERR_INVALID) return 330;
    if (tc_replies_to_message(h, -1, 0, collect_agent_message, &rnone, &count) != TC_ERR_INVALID) return 331;
    if (tc_replies_to_message(h, msg, -1, collect_agent_message, &rnone, &count) != TC_ERR_INVALID) return 332;
    if (tc_replies_to_message(h, msg, 0, 0, 0, &count) != TC_ERR_INVALID) return 333;
    if (tc_replies_to_message(0, msg, 0, collect_agent_message, &rnone, &count) != TC_ERR_INVALID) return 334;
    /* Task status transition (arch-01): task2 was added
     * "working"; move it on and read the one row back. The
     * sibling task (tasks.ids[0], "assigned") must not move,
     * and re-setting the same status is a safe retry. */
    if (tc_task_set_status(h, task2, "done") != TC_OK) return 335;
    struct seen_task_get done_task = {0};
    if (tc_task_get(h, task2, collect_task_get, &done_task) != TC_OK) return 336;
    if (done_task.n != 1 || done_task.id != task2) return 337;
    if (strcmp(done_task.status, "done") != 0) return 338;
    if (strcmp(done_task.task, "listing API") != 0) return 339; /* text untouched */
    if (done_task.room_id != room || done_task.agent_id != agent) return 340;
    struct seen_task_get still_task = {0};
    if (tc_task_get(h, tasks.ids[0], collect_task_get, &still_task) != TC_OK) return 341;
    if (strcmp(still_task.status, "assigned") != 0) return 342; /* sibling unmoved */
    if (tc_task_set_status(h, task2, "done") != TC_OK) return 343; /* idempotent */
    if (tc_task_set_status(h, task2, "blocked-owner") != TC_OK) return 344;
    struct seen_task_get free_task = {0};
    if (tc_task_get(h, task2, collect_task_get, &free_task) != TC_OK) return 345;
    if (strcmp(free_task.status, "blocked-owner") != 0) return 346;
    /* Absent id is NOT_FOUND like the getters; invalid changes
     * nothing, so the status above survives every bad call. */
    if (tc_task_set_status(h, 999999, "done") != TC_ERR_NOT_FOUND) return 347;
    if (tc_task_set_status(h, 0, "done") != TC_ERR_INVALID) return 348;
    if (tc_task_set_status(h, -1, "done") != TC_ERR_INVALID) return 349;
    if (tc_task_set_status(h, task2, 0) != TC_ERR_INVALID) return 350;
    if (tc_task_set_status(h, task2, "") != TC_ERR_INVALID) return 351;
    if (tc_task_set_status(0, task2, "done") != TC_ERR_INVALID) return 352;
    struct seen_task_get kept_task = {0};
    if (tc_task_get(h, task2, collect_task_get, &kept_task) != TC_OK) return 353;
    if (strcmp(kept_task.status, "blocked-owner") != 0) return 354;
    /* Membership point query (arch-08): agent joined room via
     * assign; a fresh agent belongs nowhere. Non-member and
     * absent room/agent are TC_OK 0, invalid keeps the
     * sentinel, and checking never creates membership. */
    int member = -1;
    if (tc_member_check(h, room, agent, &member) != TC_OK) return 355;
    if (member != 1) return 356;
    long agent_outsider = 0;
    if (tc_agent_ensure(h, "arch-08", "architecture", &agent_outsider) != TC_OK || agent_outsider <= 0) return 357;
    member = -1;
    if (tc_member_check(h, room, agent_outsider, &member) != TC_OK) return 358;
    if (member != 0) return 359;          /* non-member: 0, not error */
    member = -1;
    if (tc_member_check(h, 999999, agent, &member) != TC_OK) return 360;
    if (member != 0) return 361;          /* absent room: 0 */
    member = -1;
    if (tc_member_check(h, room, 999999, &member) != TC_OK) return 362;
    if (member != 0) return 363;          /* absent agent: 0 */
    member = 7;
    if (tc_member_check(h, 0, agent, &member) != TC_ERR_INVALID) return 364;
    if (member != 7) return 365;          /* sentinel kept */
    if (tc_member_check(h, room, -1, &member) != TC_ERR_INVALID) return 366;
    if (member != 7) return 367;
    if (tc_member_check(h, room, agent, 0) != TC_ERR_INVALID) return 368;
    if (tc_member_check(0, room, agent, &member) != TC_ERR_INVALID) return 369;
    if (member != 7) return 370;
    member = -1;
    if (tc_member_check(h, room, agent_outsider, &member) != TC_OK) return 371;
    if (member != 0) return 372;          /* check did not join them */
    /* Membership removal (arch-09): join the outsider, remove
     * them, and the room must refuse their posts again. Only
     * the members row goes: room message/task counts are
     * unchanged across join+remove, the sibling member stays,
     * removal is idempotent (non-member/absent ids are TC_OK,
     * mirroring ensure), invalid calls change nothing, and
     * ensure re-joins afterwards. */
    tc_room_counts counts_before = {-1, -1, -1};
    if (tc_count_room(h, room, &counts_before) != TC_OK) return 373;
    if (tc_member_ensure(h, room, agent_outsider) != TC_OK) return 374;
    member = -1;
    if (tc_member_check(h, room, agent_outsider, &member) != TC_OK) return 375;
    if (member != 1) return 376;          /* joined */
    tc_agent_counts outsider_counts = {-1, -1, -1};
    if (tc_count_agent(h, agent_outsider, &outsider_counts) != TC_OK) return 377;
    if (outsider_counts.rooms != 1) return 378;
    if (tc_member_remove(h, room, agent_outsider) != TC_OK) return 379;
    member = -1;
    if (tc_member_check(h, room, agent_outsider, &member) != TC_OK) return 380;
    if (member != 0) return 381;          /* removed */
    if (tc_count_agent(h, agent_outsider, &outsider_counts) != TC_OK) return 382;
    if (outsider_counts.rooms != 0) return 383;
    tc_room_counts counts_after = {-1, -1, -1};
    if (tc_count_room(h, room, &counts_after) != TC_OK) return 384;
    if (counts_after.messages != counts_before.messages) return 385;
    if (counts_after.tasks != counts_before.tasks) return 386;
    if (counts_after.members != counts_before.members) return 387;
    long removed_post = 0;
    if (tc_message_post(h, room, agent_outsider, "after removal", 0,
                        &removed_post) != TC_ERR_NOT_MEMBER) return 388;
    if (tc_member_remove(h, room, agent_outsider) != TC_OK) return 389;
    if (tc_member_remove(h, 999999, agent_outsider) != TC_OK) return 390;
    if (tc_member_remove(h, room, 999999) != TC_OK) return 391;
    if (tc_member_remove(h, 0, agent) != TC_ERR_INVALID) return 392;
    if (tc_member_remove(h, room, -1) != TC_ERR_INVALID) return 393;
    if (tc_member_remove(0, room, agent) != TC_ERR_INVALID) return 394;
    member = -1;
    if (tc_member_check(h, room, agent, &member) != TC_OK) return 395;
    if (member != 1) return 396;          /* sibling untouched */
    if (tc_member_ensure(h, room, agent_outsider) != TC_OK) return 397;
    member = -1;
    if (tc_member_check(h, room, agent_outsider, &member) != TC_OK) return 398;
    if (member != 1) return 399;          /* re-joined */
    if (tc_member_remove(h, room, agent_outsider) != TC_OK) return 400;
    member = -1;
    if (tc_member_check(h, room, agent_outsider, &member) != TC_OK) return 401;
    if (member != 0) return 402;          /* cycle repeats cleanly */
    tc_close(h); tc_close(0);
    printf("public-header-ok %s\n", tc_version_string());
    return 0;
}
