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
#define TC_VERSION_MINOR 1
#define TC_VERSION_PATCH 0
#define TC_VERSION_STRING "0.1.0"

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

/* Version string of the linked library, e.g. "0.1.0". Never NULL. */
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

#ifdef __cplusplus
}
#endif

#endif /* TEAMCHAT_H */
