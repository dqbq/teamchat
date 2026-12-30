#include "form.h"
#include <string.h>

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void tc_api_urldecode(char *s)
{
    if (!s) return;
    char *r = s, *w = s;
    while (*r) {
        if (*r == '+') { *w++ = ' '; r++; continue; }
        if (*r == '%' && r[1] && r[2]) {
            int hi = hex_digit(r[1]), lo = hex_digit(r[2]);
            int byte = (hi >= 0 && lo >= 0) ? hi * 16 + lo : -1;
            if (byte > 0) { *w++ = (char)byte; r += 3; continue; }
            /* %00 and non-hex escapes stay literal (see form.h). */
        }
        *w++ = *r++;
    }
    *w = 0;
}

/* Decoded length of a raw field value slice, under the same
   rules tc_api_urldecode applies: '+' and a valid %XX (byte
   > 0) are one byte, %00 / non-hex escapes stay literal. The
   slice bound matters: a '%' near the '&' must not borrow hex
   digits from the next field. */
static size_t form_decoded_len(const char *p, size_t l)
{
    size_t d = 0;
    for (size_t i = 0; i < l; ) {
        if (p[i] == '%' && i + 2 < l) {
            int hi = hex_digit(p[i + 1]), lo = hex_digit(p[i + 2]);
            if (hi >= 0 && lo >= 0 && hi * 16 + lo > 0) {
                d++; i += 3; continue;
            }
        }
        d++; i++;
    }
    return d;
}

int tc_api_form_field(const char *body, const char *key,
                      char *out, size_t n)
{
    if (!body || !key || !out || n == 0) return 0;
    size_t k = strlen(key);
    const char *p = body;
    while (p) {
        if (!strncmp(p, key, k) && p[k] == '=') {
            p += k + 1;
            const char *e = strchr(p, '&');
            size_t l = e ? (size_t)(e - p) : strlen(p);
            /* api-07: refuse, never truncate (see form.h). The
               length pass runs first so out stays untouched. */
            if (form_decoded_len(p, l) >= n) return -1;
            size_t w = 0;
            for (size_t i = 0; i < l; ) {
                if (p[i] == '+') { out[w++] = ' '; i++; continue; }
                if (p[i] == '%' && i + 2 < l) {
                    int hi = hex_digit(p[i + 1]);
                    int lo = hex_digit(p[i + 2]);
                    int byte = (hi >= 0 && lo >= 0)
                               ? hi * 16 + lo : -1;
                    if (byte > 0) {
                        out[w++] = (char)byte; i += 3; continue;
                    }
                }
                out[w++] = p[i++];
            }
            out[w] = 0;
            return 1;
        }
        p = strchr(p, '&');
        if (p) p++;
    }
    return 0;
}

int tc_api_query_value(const char *target, const char *key,
                       char *out, size_t n)
{
    if (!target || !key || !out || n == 0) return 0;
    const char *q = strchr(target, '?');
    if (!q) return 0;
    size_t k = strlen(key);
    /* Walk parameters at their boundaries, as room_param does:
       the first '?' opens the query and only '&' separates
       parameters, so a '?' inside a value (room=a?since=9) or
       text after the target (a header carrying &since=9) can
       never supply a parameter the query itself did not. */
    for (const char *p = q + 1; *p && *p != ' ' && *p != '\r' &&
                               *p != '\n'; ) {
        const char *e = p;
        while (*e && *e != '&' && *e != ' ' && *e != '\r' &&
               *e != '\n') e++;
        size_t plen = (size_t)(e - p);
        if (plen > k && !strncmp(p, key, k) && p[k] == '=') {
            const char *v = p + k + 1;
            size_t l = plen - k - 1;
            if (l >= n) return -1;
            memcpy(out, v, l);
            out[l] = 0;
            return 1;
        }
        if (*e != '&') break;
        p = e + 1;
    }
    return 0;
}
