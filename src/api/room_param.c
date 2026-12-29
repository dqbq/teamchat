#include "room_param.h"
#include "form.h"
#include <string.h>

int tc_api_room_param(const char *target, char *out, size_t n)
{
    if (!out || n == 0) return -1;
    if (!target) return 0;
    const char *q = strchr(target, '?');
    if (!q) return 0;
    /* Walk parameters at their boundaries: q[0] is '?', each
       later parameter starts right after '&'. A key only counts
       when it is exactly "room" followed by '=', so xroom= and
       roomx= never match. The scan stops at the end of the
       target string, so headers/body can never supply room=. */
    for (const char *p = q + 1; *p; ) {
        const char *amp = strchr(p, '&');
        size_t plen = amp ? (size_t)(amp - p) : strlen(p);
        if (plen >= 5 && !strncmp(p, "room=", 5)) {
            const char *v = p + 5;
            size_t vlen = plen - 5;
            if (vlen == 0) return 0; /* empty: caller default */
            if (vlen >= n) return -1; /* never truncate */
            memcpy(out, v, vlen);
            out[vlen] = 0;
            tc_api_urldecode(out);
            return 1;
        }
        if (!amp) break;
        p = amp + 1;
    }
    return 0;
}
