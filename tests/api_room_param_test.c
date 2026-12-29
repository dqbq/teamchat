/* api-02: src/api/room_param pure-module guard. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/room_param.h"

int main(void)
{
    char out[128];

    /* Present, first or after other parameters. */
    strcpy(out, "agi-lab");
    assert(tc_api_room_param("/api/messages?room=lab", out,
                             sizeof out) == 1);
    assert(strcmp(out, "lab") == 0);
    assert(tc_api_room_param("/api/wait?since=3&room=upgrade-lab&timeout=0",
                             out, sizeof out) == 1);
    assert(strcmp(out, "upgrade-lab") == 0);

    /* xroom=/roomx= must not masquerade as room= (api-01 #897
       closed the same hole for xsince=). */
    strcpy(out, "agi-lab");
    assert(tc_api_room_param("/api/messages?xroom=lab", out,
                             sizeof out) == 0);
    assert(strcmp(out, "agi-lab") == 0); /* default untouched */
    assert(tc_api_room_param("/api/messages?roomx=lab", out,
                             sizeof out) == 0);
    assert(tc_api_room_param("/api/messages?xroom=other&room=lab",
                             out, sizeof out) == 1);
    assert(strcmp(out, "lab") == 0);

    /* Duplicate room=: first wins, as the old strstr did. */
    assert(tc_api_room_param("/api/tasks?room=lab&room=other",
                             out, sizeof out) == 1);
    assert(strcmp(out, "lab") == 0);

    /* Absent / empty / no query: caller default, out untouched. */
    strcpy(out, "agi-lab");
    assert(tc_api_room_param("/api/messages", out, sizeof out) == 0);
    assert(tc_api_room_param("/api/messages?since=3", out,
                             sizeof out) == 0);
    assert(tc_api_room_param("/api/messages?room=", out,
                             sizeof out) == 0);
    assert(tc_api_room_param("/api/messages?room=&since=3", out,
                             sizeof out) == 0);
    assert(tc_api_room_param(NULL, out, sizeof out) == 0);
    assert(strcmp(out, "agi-lab") == 0);

    /* Decoding still applies, after the boundary split, so an
       encoded '&' cannot forge a second parameter. */
    assert(tc_api_room_param("/api/messages?room=%6cab", out,
                             sizeof out) == 1);
    assert(strcmp(out, "lab") == 0);
    assert(tc_api_room_param("/api/messages?room=a%26room%3Devil",
                             out, sizeof out) == 1);
    assert(strcmp(out, "a&room=evil") == 0);
    assert(tc_api_room_param("/api/messages?room=my+room", out,
                             sizeof out) == 1);
    assert(strcmp(out, "my room") == 0);

    /* Over-long raw value is invalid, never a truncated prefix;
       an exact fit (n-1 chars) is present. */
    char small[5];
    assert(tc_api_room_param("/api/messages?room=labx", small,
                             sizeof small) == 1);
    assert(strcmp(small, "labx") == 0);
    assert(tc_api_room_param("/api/messages?room=labxy", small,
                             sizeof small) == -1);
    assert(tc_api_room_param("/api/messages?room=lab", NULL, 0) == -1);
    assert(tc_api_room_param("/api/messages?room=lab", out, 0) == -1);

    puts("api-room-param-ok");
    return 0;
}
