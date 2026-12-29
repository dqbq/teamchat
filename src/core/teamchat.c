/* core module: public API implementation (version + errors).
 * Domain logic (rooms/agents/tasks/messages) moves here in step-2;
 * this file exists now so include/teamchat.h is real, linkable code,
 * not a spec. */
#include "teamchat.h"

const char *tc_version_string(void) {
    return TC_VERSION_STRING;
}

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
