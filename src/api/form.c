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
            if (l >= n) l = n - 1;
            memcpy(out, p, l);
            out[l] = 0;
            tc_api_urldecode(out);
            return 1;
        }
        p = strchr(p, '&');
        if (p) p++;
    }
    return 0;
}

int tc_api_query_value(const char *buf, const char *key,
                       char *out, size_t n)
{
    if (!buf || !key || !out || n == 0) return 0;
    size_t k = strlen(key);
    for (const char *p = buf; *p; p++) {
        if ((*p == '?' || *p == '&') && !strncmp(p + 1, key, k) &&
            p[1 + k] == '=') {
            const char *v = p + 1 + k + 1;
            size_t l = 0;
            while (v[l] && v[l] != '&' && v[l] != ' ' &&
                   v[l] != '\r' && v[l] != '\n') l++;
            if (l >= n) return -1;
            memcpy(out, v, l);
            out[l] = 0;
            return 1;
        }
    }
    return 0;
}
