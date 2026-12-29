/* Public header contract test: a consumer including only
 * include/teamchat.h must compile, link against src/core, and see
 * stable version/error values. Guards the library face (owner #60). */
#include <stdio.h>
#include <string.h>
#include "teamchat.h"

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
    tc_close(h); tc_close(0);
    printf("public-header-ok %s\n", tc_version_string());
    return 0;
}
