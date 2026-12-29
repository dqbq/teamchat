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
    printf("public-header-ok %s\n", tc_version_string());
    return 0;
}
