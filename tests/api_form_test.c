/* arch-08: src/api/form pure-module guard. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/form.h"

static void dec(const char *in, const char *want)
{
    char buf[128];
    snprintf(buf, sizeof buf, "%s", in);
    tc_api_urldecode(buf);
    assert(strcmp(buf, want) == 0);
}

int main(void)
{
    dec("hello+team", "hello team");
    dec("%41%62%63", "Abc");
    dec("%e2%82%ac", "\xe2\x82\xac"); /* UTF-8 bytes preserved */
    dec("100%zz", "100%zz");          /* non-hex escape literal */
    dec("a%00b", "a%00b");            /* NUL escape stays literal */
    dec("trailing%", "trailing%");
    dec("trailing%4", "trailing%4");
    dec("", "");
    tc_api_urldecode(NULL);           /* no-op, must not crash */

    char out[64];
    const char *body = "room=upgrade-lab&agent=arch-08&body=hi+there%21";
    assert(tc_api_form_field(body, "room", out, sizeof out) == 1);
    assert(strcmp(out, "upgrade-lab") == 0);
    assert(tc_api_form_field(body, "body", out, sizeof out) == 1);
    assert(strcmp(out, "hi there!") == 0);
    /* Key must sit at a field boundary: "xroom" is not "room". */
    assert(tc_api_form_field("xroom=no&room=yes", "room",
                             out, sizeof out) == 1);
    assert(strcmp(out, "yes") == 0);
    assert(tc_api_form_field(body, "missing", out, sizeof out) == 0);
    assert(tc_api_form_field(NULL, "room", out, sizeof out) == 0);
    assert(tc_api_form_field(body, "room", out, 0) == 0);
    /* api-07: too long is -1, never a truncated prefix, and
       out is left untouched so caller defaults survive. */
    char small[5];
    snprintf(small, sizeof small, "keep");
    assert(tc_api_form_field(body, "room", small, sizeof small) == -1);
    assert(strcmp(small, "keep") == 0);
    /* Exact fit (decoded length n-1) still lands whole. */
    assert(tc_api_form_field("room=abcd", "room",
                             small, sizeof small) == 1);
    assert(strcmp(small, "abcd") == 0);
    assert(tc_api_form_field("room=abcde", "room",
                             small, sizeof small) == -1);
    /* Decoded length decides: %-encoded values that decode to
       fit land whole even though the raw value is longer. */
    assert(tc_api_form_field("agent=%61%62%63%64", "agent",
                             small, sizeof small) == 1);
    assert(strcmp(small, "abcd") == 0);
    snprintf(small, sizeof small, "keep");
    assert(tc_api_form_field("agent=%61%62%63%64%65", "agent",
                             small, sizeof small) == -1);
    assert(strcmp(small, "keep") == 0);
    /* %00 stays literal, so it counts as three decoded bytes. */
    assert(tc_api_form_field("agent=a%00b", "agent",
                             small, sizeof small) == -1);
    assert(tc_api_form_field("agent=a%00b", "agent",
                             out, sizeof out) == 1);
    assert(strcmp(out, "a%00b") == 0);
    /* A '%' at the field end borrows no hex from the next
       field: "a%4" then "&62=x" decodes as itself. */
    assert(tc_api_form_field("agent=a%4&62=x", "agent",
                             out, sizeof out) == 1);
    assert(strcmp(out, "a%4") == 0);
    /* Present-but-empty fits and returns 1 with "". */
    assert(tc_api_form_field("room=&agent=x", "room",
                             out, sizeof out) == 1);
    assert(strcmp(out, "") == 0);

    const char *req = "GET /api/messages?room=lab&since=42&limit= HTTP/1.1";
    assert(tc_api_query_value(req, "since", out, sizeof out) == 1);
    assert(strcmp(out, "42") == 0);
    assert(tc_api_query_value(req, "limit", out, sizeof out) == 1);
    assert(strcmp(out, "") == 0);     /* present but empty */
    assert(tc_api_query_value(req, "timeout", out, sizeof out) == 0);
    /* xsince= must not masquerade as since=. */
    assert(tc_api_query_value("GET /x?xsince=9 HTTP/1.1", "since",
                              out, sizeof out) == 0);
    /* Too long for out is -1, never a truncated valid prefix. */
    char tiny[3];
    assert(tc_api_query_value(req, "since", tiny, sizeof tiny) == 1);
    assert(tc_api_query_value("GET /x?since=12345 HTTP/1.1", "since",
                              tiny, sizeof tiny) == -1);

    /* Target-only (test-01): the query is the only source, as
       with room=. Text after the target -- a header carrying
       &since= -- is absent, not a parameter, and its over-long
       value is not an invalid query value either. */
    assert(tc_api_query_value("/api/messages?room=lab &since=99",
                              "since", out, sizeof out) == 0);
    assert(tc_api_query_value("/api/messages?room=lab\r\n"
                              "X-Test: &since=12345",
                              "since", tiny, sizeof tiny) == 0);
    /* A '?' inside a value starts no new parameter, and the
       value itself keeps its '?'. */
    assert(tc_api_query_value("/api/messages?room=a?since=99",
                              "since", out, sizeof out) == 0);
    assert(tc_api_query_value("/x?note=a?b&since=7",
                              "note", out, sizeof out) == 1);
    assert(strcmp(out, "a?b") == 0);
    assert(tc_api_query_value("/x?note=a?b&since=7",
                              "since", out, sizeof out) == 1);
    assert(strcmp(out, "7") == 0);
    /* No '?' at all is absent, however the text is shaped;
       duplicate keys keep the first value. */
    assert(tc_api_query_value("/api/messages&since=9",
                              "since", out, sizeof out) == 0);
    assert(tc_api_query_value("/x?since=1&since=2",
                              "since", out, sizeof out) == 1);
    assert(strcmp(out, "1") == 0);

    puts("api-form-ok");
    return 0;
}
