/* core module: public API implementation.
 * Thin facade over internal core (src/core/core.c) + db storage;
 * sqlite types stay inside this file, never in include/teamchat.h. */
#include "teamchat.h"
#include "core.h"
#include "../db/db.h"
#include <stdlib.h>
#include <string.h>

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

static long clamp_limit(long limit) {
    if (limit == 0) return 200;
    return limit > 1000 ? 1000 : limit;
}
static const char *col_text(sqlite3_stmt *st, int col) {
    const char *s = (const char *)sqlite3_column_text(st, col);
    return s ? s : "";
}

tc_error tc_tasks_in_room(tc_handle *h, long room_id, long limit,
                          tc_task_cb cb, void *ctx, long *out_count) {
    if (!h || !h->db || room_id <= 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT t.id,t.room_id,t.agent_id,a.name,t.task,"
        "COALESCE(t.status,'assigned'),COALESCE(t.created,'') "
        "FROM tasks t JOIN agents a ON a.id=t.agent_id "
        "WHERE t.room_id=? ORDER BY t.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, room_id);
    sqlite3_bind_int64(st, 2, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_task_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.room_id = (long)sqlite3_column_int64(st, 1);
        view.agent_id = (long)sqlite3_column_int64(st, 2);
        view.agent_name = col_text(st, 3);
        view.task = col_text(st, 4);
        view.status = col_text(st, 5);
        view.created = col_text(st, 6);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_rooms_list(tc_handle *h, long limit,
                       tc_room_cb cb, void *ctx, long *out_count) {
    if (!h || !h->db || limit < 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT r.id,r.name,r.topic,COALESCE(r.created,''),"
        "(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) "
        "FROM rooms r ORDER BY r.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_room_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.name = col_text(st, 1);
        view.topic = col_text(st, 2);
        view.created = col_text(st, 3);
        view.message_count = (long)sqlite3_column_int64(st, 4);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_agents_list(tc_handle *h, long limit,
                        tc_agent_cb cb, void *ctx, long *out_count) {
    if (!h || !h->db || limit < 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT a.id,a.name,a.role,COALESCE(a.created,''),"
        "(SELECT COUNT(*) FROM messages m WHERE m.agent_id=a.id) "
        "FROM agents a ORDER BY a.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_agent_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.name = col_text(st, 1);
        view.role = col_text(st, 2);
        view.created = col_text(st, 3);
        view.message_count = (long)sqlite3_column_int64(st, 4);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_members_in_room(tc_handle *h, long room_id, long limit,
                            tc_member_cb cb, void *ctx, long *out_count) {
    if (!h || !h->db || room_id <= 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT m.room_id,m.agent_id,a.name,a.role "
        "FROM members m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? ORDER BY m.agent_id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, room_id);
    sqlite3_bind_int64(st, 2, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_member_view view;
        view.room_id = (long)sqlite3_column_int64(st, 0);
        view.agent_id = (long)sqlite3_column_int64(st, 1);
        view.agent_name = col_text(st, 2);
        view.role = col_text(st, 3);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

/* One COUNT(*) with an optional single bind (room_id > 0 binds,
 * room_id == 0 means no placeholder). -1 on storage failure;
 * counts themselves are never negative. */
static long count_rows(sqlite3 *db, const char *sql, long room_id) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) return -1;
    if (room_id > 0) sqlite3_bind_int64(st, 1, room_id);
    long n = -1;
    if (sqlite3_step(st) == SQLITE_ROW)
        n = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return n;
}

tc_error tc_count_room(tc_handle *h, long room_id, tc_room_counts *out) {
    if (!h || !h->db || room_id <= 0 || !out) return TC_ERR_INVALID;
    tc_room_counts c;
    c.messages = count_rows(h->db,
        "SELECT COUNT(*) FROM messages WHERE room_id=?", room_id);
    c.tasks = count_rows(h->db,
        "SELECT COUNT(*) FROM tasks WHERE room_id=?", room_id);
    c.members = count_rows(h->db,
        "SELECT COUNT(*) FROM members WHERE room_id=?", room_id);
    if (c.messages < 0 || c.tasks < 0 || c.members < 0)
        return TC_ERR_STORAGE;
    *out = c;
    return TC_OK;
}

tc_error tc_count_agent(tc_handle *h, long agent_id,
                        tc_agent_counts *out) {
    if (!h || !h->db || agent_id <= 0 || !out) return TC_ERR_INVALID;
    tc_agent_counts c;
    c.messages = count_rows(h->db,
        "SELECT COUNT(*) FROM messages WHERE agent_id=?", agent_id);
    c.tasks = count_rows(h->db,
        "SELECT COUNT(*) FROM tasks WHERE agent_id=?", agent_id);
    c.rooms = count_rows(h->db,
        "SELECT COUNT(*) FROM members WHERE agent_id=?", agent_id);
    if (c.messages < 0 || c.tasks < 0 || c.rooms < 0)
        return TC_ERR_STORAGE;
    *out = c;
    return TC_OK;
}

tc_error tc_count_totals(tc_handle *h, tc_totals *out) {
    if (!h || !h->db || !out) return TC_ERR_INVALID;
    tc_totals t;
    t.rooms = count_rows(h->db, "SELECT COUNT(*) FROM rooms", 0);
    t.agents = count_rows(h->db, "SELECT COUNT(*) FROM agents", 0);
    t.messages = count_rows(h->db, "SELECT COUNT(*) FROM messages", 0);
    t.tasks = count_rows(h->db, "SELECT COUNT(*) FROM tasks", 0);
    if (t.rooms < 0 || t.agents < 0 || t.messages < 0 || t.tasks < 0)
        return TC_ERR_STORAGE;
    *out = t;
    return TC_OK;
}

tc_error tc_room_get(tc_handle *h, long room_id,
                     tc_room_cb cb, void *ctx) {
    if (!h || !h->db || room_id <= 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT r.id,r.name,r.topic,COALESCE(r.created,''),"
        "(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) "
        "FROM rooms r WHERE r.id=?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, room_id);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_DONE) { sqlite3_finalize(st); return TC_ERR_NOT_FOUND; }
    if (rc != SQLITE_ROW) { sqlite3_finalize(st); return TC_ERR_STORAGE; }
    tc_room_view view;
    view.id = (long)sqlite3_column_int64(st, 0);
    view.name = col_text(st, 1);
    view.topic = col_text(st, 2);
    view.created = col_text(st, 3);
    view.message_count = (long)sqlite3_column_int64(st, 4);
    cb(ctx, &view); /* exactly once; return ignored, nothing to stop */
    sqlite3_finalize(st);
    return TC_OK;
}

tc_error tc_agent_get(tc_handle *h, long agent_id,
                      tc_agent_cb cb, void *ctx) {
    if (!h || !h->db || agent_id <= 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT a.id,a.name,a.role,COALESCE(a.created,''),"
        "(SELECT COUNT(*) FROM messages m WHERE m.agent_id=a.id) "
        "FROM agents a WHERE a.id=?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, agent_id);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_DONE) { sqlite3_finalize(st); return TC_ERR_NOT_FOUND; }
    if (rc != SQLITE_ROW) { sqlite3_finalize(st); return TC_ERR_STORAGE; }
    tc_agent_view view;
    view.id = (long)sqlite3_column_int64(st, 0);
    view.name = col_text(st, 1);
    view.role = col_text(st, 2);
    view.created = col_text(st, 3);
    view.message_count = (long)sqlite3_column_int64(st, 4);
    cb(ctx, &view); /* exactly once; return ignored, nothing to stop */
    sqlite3_finalize(st);
    return TC_OK;
}

tc_error tc_task_get(tc_handle *h, long task_id,
                     tc_task_cb cb, void *ctx) {
    if (!h || !h->db || task_id <= 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT t.id,t.room_id,t.agent_id,a.name,t.task,"
        "COALESCE(t.status,'assigned'),COALESCE(t.created,'') "
        "FROM tasks t JOIN agents a ON a.id=t.agent_id "
        "WHERE t.id=?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, task_id);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_DONE) { sqlite3_finalize(st); return TC_ERR_NOT_FOUND; }
    if (rc != SQLITE_ROW) { sqlite3_finalize(st); return TC_ERR_STORAGE; }
    tc_task_view view;
    view.id = (long)sqlite3_column_int64(st, 0);
    view.room_id = (long)sqlite3_column_int64(st, 1);
    view.agent_id = (long)sqlite3_column_int64(st, 2);
    view.agent_name = col_text(st, 3);
    view.task = col_text(st, 4);
    view.status = col_text(st, 5);
    view.created = col_text(st, 6);
    cb(ctx, &view); /* exactly once; return ignored, nothing to stop */
    sqlite3_finalize(st);
    return TC_OK;
}

tc_error tc_message_get(tc_handle *h, long message_id,
                        tc_message_cb cb, void *ctx) {
    if (!h || !h->db || message_id <= 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT m.id,m.room_id,m.agent_id,COALESCE(m.reply_to,0),"
        "a.name,m.body,COALESCE(m.created,'') "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.id=?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, message_id);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_DONE) { sqlite3_finalize(st); return TC_ERR_NOT_FOUND; }
    if (rc != SQLITE_ROW) { sqlite3_finalize(st); return TC_ERR_STORAGE; }
    tc_message_view view;
    view.id = (long)sqlite3_column_int64(st, 0);
    view.room_id = (long)sqlite3_column_int64(st, 1);
    view.agent_id = (long)sqlite3_column_int64(st, 2);
    view.reply_to = (long)sqlite3_column_int64(st, 3);
    view.agent_name = col_text(st, 4);
    view.body = col_text(st, 5);
    view.created = col_text(st, 6);
    cb(ctx, &view); /* exactly once; return ignored, nothing to stop */
    sqlite3_finalize(st);
    return TC_OK;
}

tc_error tc_messages_search(tc_handle *h, long room_id,
                            const char *needle, long limit,
                            tc_message_cb cb, void *ctx,
                            long *out_count) {
    if (!h || !h->db || room_id <= 0 || bad_name(needle) ||
        limit < 0 || !cb)
        return TC_ERR_INVALID;
    /* Build "%needle%" with LIKE metacharacters escaped so the
     * needle stays literal text (ESCAPE '\' below). Worst case
     * every byte needs an escape: 2*len + 2 '%' + NUL. */
    size_t nlen = 0;
    while (needle[nlen]) nlen++;
    char *pattern = malloc(2 * nlen + 3);
    if (!pattern) return TC_ERR_NOMEM;
    size_t w = 0;
    pattern[w++] = '%';
    for (size_t i = 0; i < nlen; i++) {
        char c = needle[i];
        if (c == '%' || c == '_' || c == '\\') pattern[w++] = '\\';
        pattern[w++] = c;
    }
    pattern[w++] = '%';
    pattern[w] = '\0';
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT m.id,m.room_id,m.agent_id,COALESCE(m.reply_to,0),"
        "a.name,m.body,COALESCE(m.created,'') "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.room_id=? AND m.body LIKE ? ESCAPE '\\' "
        "ORDER BY m.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK) {
        free(pattern);
        return TC_ERR_STORAGE;
    }
    sqlite3_bind_int64(st, 1, room_id);
    sqlite3_bind_text(st, 2, pattern, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(st, 3, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_message_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.room_id = (long)sqlite3_column_int64(st, 1);
        view.agent_id = (long)sqlite3_column_int64(st, 2);
        view.reply_to = (long)sqlite3_column_int64(st, 3);
        view.agent_name = col_text(st, 4);
        view.body = col_text(st, 5);
        view.created = col_text(st, 6);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    free(pattern);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_rooms_by_activity(tc_handle *h, long limit,
                              tc_room_activity_cb cb, void *ctx,
                              long *out_count) {
    if (!h || !h->db || limit < 0 || !cb) return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    /* Order by newest message id, not created: ids are insertion
     * order and never tie, timestamps tie within a second. Empty
     * rooms get last_message_id 0 and sort last by room id. */
    const char *sql =
        "SELECT r.id,r.name,"
        "(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id),"
        "COALESCE((SELECT MAX(m.id) FROM messages m "
        "          WHERE m.room_id=r.id),0),"
        "COALESCE((SELECT m.agent_id FROM messages m "
        "          WHERE m.room_id=r.id ORDER BY m.id DESC LIMIT 1),0),"
        "COALESCE((SELECT m.created FROM messages m "
        "          WHERE m.room_id=r.id ORDER BY m.id DESC LIMIT 1),'') "
        "FROM rooms r ORDER BY 4 DESC,r.id ASC LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_room_activity_view view;
        view.room_id = (long)sqlite3_column_int64(st, 0);
        view.name = col_text(st, 1);
        view.message_count = (long)sqlite3_column_int64(st, 2);
        view.last_message_id = (long)sqlite3_column_int64(st, 3);
        view.last_agent_id = (long)sqlite3_column_int64(st, 4);
        view.last_created = col_text(st, 5);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_rooms_for_agent(tc_handle *h, long agent_id, long limit,
                            tc_room_cb cb, void *ctx, long *out_count) {
    if (!h || !h->db || agent_id <= 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT r.id,r.name,r.topic,COALESCE(r.created,''),"
        "(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) "
        "FROM rooms r JOIN members mb ON mb.room_id=r.id "
        "WHERE mb.agent_id=? ORDER BY r.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, agent_id);
    sqlite3_bind_int64(st, 2, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_room_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.name = col_text(st, 1);
        view.topic = col_text(st, 2);
        view.created = col_text(st, 3);
        view.message_count = (long)sqlite3_column_int64(st, 4);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_tasks_for_agent(tc_handle *h, long agent_id, long limit,
                            tc_task_cb cb, void *ctx, long *out_count) {
    if (!h || !h->db || agent_id <= 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT t.id,t.room_id,t.agent_id,a.name,t.task,"
        "COALESCE(t.status,'assigned'),COALESCE(t.created,'') "
        "FROM tasks t JOIN agents a ON a.id=t.agent_id "
        "WHERE t.agent_id=? ORDER BY t.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, agent_id);
    sqlite3_bind_int64(st, 2, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_task_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.room_id = (long)sqlite3_column_int64(st, 1);
        view.agent_id = (long)sqlite3_column_int64(st, 2);
        view.agent_name = col_text(st, 3);
        view.task = col_text(st, 4);
        view.status = col_text(st, 5);
        view.created = col_text(st, 6);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_messages_for_agent(tc_handle *h, long agent_id,
                               long limit, tc_message_cb cb,
                               void *ctx, long *out_count) {
    if (!h || !h->db || agent_id <= 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT m.id,m.room_id,m.agent_id,COALESCE(m.reply_to,0),"
        "a.name,m.body,COALESCE(m.created,'') "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.agent_id=? ORDER BY m.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, agent_id);
    sqlite3_bind_int64(st, 2, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_message_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.room_id = (long)sqlite3_column_int64(st, 1);
        view.agent_id = (long)sqlite3_column_int64(st, 2);
        view.reply_to = (long)sqlite3_column_int64(st, 3);
        view.agent_name = col_text(st, 4);
        view.body = col_text(st, 5);
        view.created = col_text(st, 6);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_latest_message_id(tc_handle *h, long room_id,
                              long *out_id) {
    if (!h || !h->db || room_id <= 0 || !out_id)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    const char *sql =
        "SELECT COALESCE(MAX(id),0) FROM messages WHERE room_id=?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, room_id);
    int rc = sqlite3_step(st);
    if (rc != SQLITE_ROW) { sqlite3_finalize(st); return TC_ERR_STORAGE; }
    *out_id = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return TC_OK;
}

/* One single-integer PRAGMA (schema_version / user_version).
 * The SQL is always a fixed literal from below, never caller
 * input. Returns 0 on success, -1 when the check cannot run. */
static int pragma_long(sqlite3 *db, const char *sql, long *out) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        *out = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return rc == SQLITE_ROW ? 0 : -1;
}

/* Count rows of a fixed-literal PRAGMA. When ok_row is set, a
 * row reading exactly "ok" is the healthy verdict of
 * integrity_check and is not counted; every other row is one
 * reported problem. Returns 0 on success, -1 on failure. */
static int pragma_count(sqlite3 *db, const char *sql, int ok_row,
                        long *out) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return -1;
    long n = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (ok_row) {
            const char *row = col_text(st, 0);
            if (strcmp(row, "ok") == 0) continue;
        }
        n++;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return -1;
    *out = n;
    return 0;
}

tc_error tc_db_integrity_check(tc_handle *h, tc_db_integrity *out) {
    if (!h || !h->db || !out) return TC_ERR_INVALID;
    /* Build into a local first: *out is written only when every
     * check ran, so a failure never leaves half-fresh numbers
     * behind for the caller to mistake for a verdict. */
    tc_db_integrity r;
    if (pragma_count(h->db, "PRAGMA integrity_check", 1,
                     &r.integrity_errors) != 0)
        return TC_ERR_STORAGE;
    if (pragma_count(h->db, "PRAGMA foreign_key_check", 0,
                     &r.fk_violations) != 0)
        return TC_ERR_STORAGE;
    if (pragma_long(h->db, "PRAGMA schema_version",
                    &r.schema_version) != 0)
        return TC_ERR_STORAGE;
    if (pragma_long(h->db, "PRAGMA user_version",
                    &r.user_version) != 0)
        return TC_ERR_STORAGE;
    *out = r;
    return TC_OK;
}

tc_error tc_db_orphan_check(tc_handle *h, tc_db_orphans *out) {
    if (!h || !h->db || !out) return TC_ERR_INVALID;
    /* LEFT JOIN ... IS NULL, not foreign_key_check: legacy
     * databases whose tables declare no REFERENCES report no FK
     * violations even with orphaned rows, and a NULL room/agent
     * id is orphaned too (no JOIN listing can show it). Fixed
     * literal SQL only, no caller input. Build into a local
     * first so *out is written only when every count ran. */
    tc_db_orphans r;
    r.messages_missing_room = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "LEFT JOIN rooms r ON r.id=m.room_id WHERE r.id IS NULL", 0);
    r.messages_missing_agent = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "LEFT JOIN agents a ON a.id=m.agent_id WHERE a.id IS NULL", 0);
    r.dangling_replies = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "LEFT JOIN messages p ON p.id=m.reply_to "
        "WHERE COALESCE(m.reply_to,0) > 0 AND p.id IS NULL", 0);
    r.tasks_missing_room = count_rows(h->db,
        "SELECT COUNT(*) FROM tasks t "
        "LEFT JOIN rooms r ON r.id=t.room_id WHERE r.id IS NULL", 0);
    r.tasks_missing_agent = count_rows(h->db,
        "SELECT COUNT(*) FROM tasks t "
        "LEFT JOIN agents a ON a.id=t.agent_id WHERE a.id IS NULL", 0);
    r.members_missing_room = count_rows(h->db,
        "SELECT COUNT(*) FROM members m "
        "LEFT JOIN rooms r ON r.id=m.room_id WHERE r.id IS NULL", 0);
    r.members_missing_agent = count_rows(h->db,
        "SELECT COUNT(*) FROM members m "
        "LEFT JOIN agents a ON a.id=m.agent_id WHERE a.id IS NULL", 0);
    /* db-12: parent exists but in another room. The dangling
     * count above cannot see it (the join hits), yet the stored
     * link crosses the isolation boundary reply_integrity
     * enforces on every write, so only legacy/hand-edited rows
     * count here. NULL parent room differs from any child room
     * under IS NOT, so a parent orphaned from its room still
     * counts rather than comparing equal by NULL. */
    r.cross_room_replies = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "JOIN messages p ON p.id=m.reply_to "
        "WHERE COALESCE(m.reply_to,0) > 0 "
        "AND p.room_id IS NOT m.room_id", 0);
    /* db-13: reply_to naming the row itself. The parent
     * exists in the same room, so dangling/cross-room both
     * miss it, but no write path can mint it -- the target
     * must pre-exist the reply. id > 0 keeps the reply_to=0
     * opener convention (and NULL, which never equals id)
     * uncounted. */
    r.self_replies = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "WHERE m.id > 0 AND m.reply_to = m.id", 0);
    /* db-14: negative reply_to. Dangling requires > 0 (and
     * cross-room/self likewise), so a negative link read
     * healthy, yet no write path can mint it -- the facade
     * refuses reply_to < 0. NULL is not < 0 and 0 is the
     * opener convention, so neither counts. */
    r.negative_replies = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "WHERE m.reply_to < 0", 0);
    /* db-15: reply_to naming a later message. The parent
     * exists in the same room, so dangling/cross-room/
     * self/negative all miss it, but no write path can mint
     * it -- the target must pre-exist the reply, so a
     * legitimate reply_to is always < id. The JOIN keeps
     * categories disjoint: a missing later parent is
     * dangling only, never also future. db-16: the same-
     * room IS keeps a later cross-room parent cross-room
     * only, never also future. NULL never compares > id
     * and 0 (opener) is never > a real id. */
    r.future_replies = count_rows(h->db,
        "SELECT COUNT(*) FROM messages m "
        "JOIN messages p ON p.id=m.reply_to "
        "WHERE m.reply_to > m.id "
        "AND p.room_id IS m.room_id", 0);
    if (r.messages_missing_room < 0 || r.messages_missing_agent < 0 ||
        r.dangling_replies < 0 || r.tasks_missing_room < 0 ||
        r.tasks_missing_agent < 0 || r.members_missing_room < 0 ||
        r.members_missing_agent < 0 || r.cross_room_replies < 0 ||
        r.self_replies < 0 || r.negative_replies < 0 ||
        r.future_replies < 0)
        return TC_ERR_STORAGE;
    r.total = r.messages_missing_room + r.messages_missing_agent +
              r.dangling_replies + r.tasks_missing_room +
              r.tasks_missing_agent + r.members_missing_room +
              r.members_missing_agent + r.cross_room_replies +
              r.self_replies + r.negative_replies + r.future_replies;
    *out = r;
    return TC_OK;
}

tc_error tc_replies_to_message(tc_handle *h, long message_id,
                               long limit, tc_message_cb cb,
                               void *ctx, long *out_count) {
    if (!h || !h->db || message_id <= 0 || limit < 0 || !cb)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    /* Direct children only: reply_to = the named message, never
     * a recursive walk -- depth is the caller's decision. */
    const char *sql =
        "SELECT m.id,m.room_id,m.agent_id,COALESCE(m.reply_to,0),"
        "a.name,m.body,COALESCE(m.created,'') "
        "FROM messages m JOIN agents a ON a.id=m.agent_id "
        "WHERE m.reply_to=? ORDER BY m.id LIMIT ?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, message_id);
    sqlite3_bind_int64(st, 2, clamp_limit(limit));
    long count = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        tc_message_view view;
        view.id = (long)sqlite3_column_int64(st, 0);
        view.room_id = (long)sqlite3_column_int64(st, 1);
        view.agent_id = (long)sqlite3_column_int64(st, 2);
        view.reply_to = (long)sqlite3_column_int64(st, 3);
        view.agent_name = col_text(st, 4);
        view.body = col_text(st, 5);
        view.created = col_text(st, 6);
        count++;
        if (cb(ctx, &view) != 0) break; /* early stop is not an error */
    }
    sqlite3_finalize(st);
    if (out_count) *out_count = count;
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return TC_OK;
}

tc_error tc_task_set_status(tc_handle *h, long task_id,
                            const char *status) {
    if (!h || !h->db || task_id <= 0 || bad_name(status))
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    /* One named row, status column only: room/agent/text and
     * every other task are outside this statement by construction.
     * Status is bound, never interpolated, so free-form caller
     * vocabulary cannot become SQL. */
    const char *sql = "UPDATE tasks SET status=? WHERE id=?";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_text(st, 1, status, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(st, 2, task_id);
    int rc = sqlite3_step(st);
    /* changes() counts the matched row even when the new status
     * equals the old, which is what makes a retry idempotent;
     * zero means the id names no task. Read it before finalize. */
    long changed = (rc == SQLITE_DONE) ? (long)sqlite3_changes(h->db) : -1;
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_ERR_STORAGE;
    return changed > 0 ? TC_OK : TC_ERR_NOT_FOUND;
}

tc_error tc_member_check(tc_handle *h, long room_id,
                         long agent_id, int *out) {
    if (!h || !h->db || room_id <= 0 || agent_id <= 0 || !out)
        return TC_ERR_INVALID;
    sqlite3_stmt *st = NULL;
    /* Point query on the members table itself, not a listing
     * walk: the answer stays exact however large the room is.
     * An absent room/agent simply matches no row, which is the
     * same 0 a non-member gets. */
    const char *sql =
        "SELECT 1 FROM members WHERE room_id=? AND agent_id=? LIMIT 1";
    if (sqlite3_prepare_v2(h->db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_ERR_STORAGE;
    sqlite3_bind_int64(st, 1, room_id);
    sqlite3_bind_int64(st, 2, agent_id);
    int rc = sqlite3_step(st);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) return TC_ERR_STORAGE;
    *out = (rc == SQLITE_ROW) ? 1 : 0;
    return TC_OK;
}

tc_error tc_member_remove(tc_handle *h, long room_id,
                          long agent_id) {
    if (!h || !h->db || room_id <= 0 || agent_id <= 0)
        return TC_ERR_INVALID;
    /* Domain write lives in core (tc_remove_member); verify the
     * goal state afterwards, as tc_member_ensure does, so a
     * silently failed delete is TC_ERR_STORAGE, never a false
     * TC_OK. A non-member/absent id already satisfies the goal
     * state, which is what makes removal idempotent. */
    if (!tc_remove_member(h->db, room_id, agent_id))
        return TC_ERR_STORAGE;
    return tc_is_member(h->db, room_id, agent_id)
               ? TC_ERR_STORAGE : TC_OK;
}
