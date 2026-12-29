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
    tc_close(h); tc_close(0);
    printf("public-header-ok %s\n", tc_version_string());
    return 0;
}
