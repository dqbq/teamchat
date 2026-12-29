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

tc_error tc_messages_since(tc_handle *h, long room_id, long since_id,
                           long limit, tc_message_cb cb, void *ctx,
                           long *out_count) {
    if (!h || !h->db || room_id <= 0 || since_id < 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    if (limit == 0) limit = 200;
    if (limit > 1000) limit = 1000;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT m.id,m.room_id,m.agent_id,COALESCE(m.reply_to,0),"
        "a.name,m.body,COALESCE(m.created,'') "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, room_id);
    sqlite3_bind_int64(st, 2, since_id);
    sqlite3_bind_int64(st, 3, limit);
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_message_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.room_id = (long)sqlite3_column_int64(st, 1);
        view.agent_id = (long)sqlite3_column_int64(st, 2);
        view.reply_to = (long)sqlite3_column_int64(st, 3);
        view.agent_name = (const char *)sqlite3_column_text(st, 4);
        view.body = (const char *)sqlite3_column_text(st, 5);
        view.created = (const char *)sqlite3_column_text(st, 6);
        if (!view.agent_name) view.agent_name = "";
        if (!view.body) view.body = "";
        if (!view.created) view.created = "";
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}
