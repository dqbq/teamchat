/* core module: public API implementation.
 * Thin facade over internal core (src/core/core.c) + db storage;
 * sqlite types stay inside this file, never in include/teamchat.h. */
#include "teamchat.h"
#include "core.h"
#include "../db/db.h"
#include <stdlib.h>

struct tc_handle { sqlite3 *db; };

const char *tc_version_string(void) { return TC_VERSION_STRING; }

const char *tc_strerror(tc_error err) {
    switch (err) {
    case TC_OK:             return "ok";
    case TC_ERR_INVALID:    return "invalid argument";
    case TC_ERR_NOT_FOUND:  return "not found";
    case TC_ERR_NOT_MEMBER: return "not a room member";
    case TC_ERR_STORAGE:    return "storage failure";
    case TC_ERR_NOMEM:      return "out of memory";
    }
    return "unknown error";
}

static int bad_name(const char *s) { return !s || !*s; }
static tc_error put_id(long id, long *out) {
    if (id < 0) return TC_ERR_STORAGE;
    if (out) *out = id;
    return TC_OK;
}

tc_error tc_open(const char *path, tc_handle **out) {
    if (bad_name(path) || !out) return TC_ERR_INVALID;
    tc_handle *h = malloc(sizeof *h);
    if (!h) return TC_ERR_NOMEM;
    if (tc_db_open(path, &h->db) != 0) { free(h); return TC_ERR_STORAGE; }
    *out = h;
    return TC_OK;
}

void tc_close(tc_handle *h) {
    if (!h) return;
    if (h->db) sqlite3_close(h->db);
    free(h);
}

tc_error tc_room_ensure(tc_handle *h, const char *name, const char *topic, long *out_id) {
    if (!h || bad_name(name)) return TC_ERR_INVALID;
    return put_id(tc_ensure_room(h->db, name, topic ? topic : ""), out_id);
}
tc_error tc_agent_ensure(tc_handle *h, const char *name, const char *role, long *out_id) {
    if (!h || bad_name(name)) return TC_ERR_INVALID;
    return put_id(tc_ensure_agent(h->db, name, role ? role : ""), out_id);
}
tc_error tc_room_id_of(tc_handle *h, const char *name, long *out_id) {
    if (!h || bad_name(name) || !out_id) return TC_ERR_INVALID;
    long id = tc_room_id(h->db, name);
    if (id < 0) return TC_ERR_NOT_FOUND;
    *out_id = id; return TC_OK;
}
tc_error tc_agent_id_of(tc_handle *h, const char *name, long *out_id) {
    if (!h || bad_name(name) || !out_id) return TC_ERR_INVALID;
    long id = tc_agent_id(h->db, name);
    if (id < 0) return TC_ERR_NOT_FOUND;
    *out_id = id; return TC_OK;
}
tc_error tc_member_ensure(tc_handle *h, long room_id, long agent_id) {
    if (!h || room_id <= 0 || agent_id <= 0) return TC_ERR_INVALID;
    tc_ensure_member(h->db, room_id, agent_id);
    return tc_is_member(h->db, room_id, agent_id) ? TC_OK : TC_ERR_STORAGE;
}
tc_error tc_assign_task(tc_handle *h, long room_id, long agent_id, const char *task) {
    if (!h || room_id <= 0 || agent_id <= 0 || bad_name(task)) return TC_ERR_INVALID;
    tc_assign(h->db, room_id, agent_id, task);
    return TC_OK;
}
tc_error tc_task_add(tc_handle *h, long room_id, long agent_id,
                     const char *task, const char *status, long *out_id) {
    if (!h || room_id <= 0 || agent_id <= 0 || bad_name(task)) return TC_ERR_INVALID;
    return put_id(tc_add_task(h->db, room_id, agent_id, task,
                              status ? status : "assigned"), out_id);
}
tc_error tc_message_post(tc_handle *h, long room_id, long agent_id,
                         const char *body, long reply_to, long *out_id) {
    if (!h || room_id <= 0 || agent_id <= 0 || bad_name(body) || reply_to < 0)
        return TC_ERR_INVALID;
    if (!tc_is_member(h->db, room_id, agent_id)) return TC_ERR_NOT_MEMBER;
    return put_id(tc_post(h->db, room_id, agent_id, body, reply_to), out_id);
}
