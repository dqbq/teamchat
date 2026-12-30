/* expect_header: judge the Expect field at the HTTP
   boundary (security-09). Pure logic, no I/O, no
   allocation, mirroring host_header and the header
   guards beside it.

   Why: the only expectation this server understands is
   100-continue (curl sends it for larger bodies and waits
   for the interim response before sending the body).
   Nothing judged the field itself: the continue check
   substring-scanned the whole header block, so the token
   inside any other field value ("X-Note: 100-continue")
   triggered a 100 Continue nobody asked for, while an
   unknown expectation ("Expect: banana") was silently
   ignored and the request served -- and a POST in that
   shape landed. RFC 9110 requires a server that receives
   an Expect value it does not understand or cannot meet
   to answer 417, and a proxy in front (ngrok) may honour
   or reject expectations this server ignored. Two parsers
   disagreeing about what the client is waiting for is the
   framing-disagreement shape the neighbouring guards
   refuse for the rest of the header block.

   The only legal shape is exactly one Expect field whose
   value, after trimming surrounding SP/HTAB, is exactly
   "100-continue" ignoring ASCII case. An empty value, a
   duplicate field (even an identical one), a comma list,
   parameters ("100-continue;x=1"), or any other token is
   refused. No browser, curl, or PAGE fetch sends any
   other Expect shape, so refusal costs no real client.
   The field name match is ASCII case-insensitive and
   exact: "X-Expect" is not Expect and neither satisfies
   nor violates the rule, and the token inside another
   field's value never triggers a continue.

   Scope is the header block only: the blank line ends it
   and the body is never scanned, so an "Expect:" line
   inside a posted body is inert. This is header-shape
   integrity only -- it is not authentication and claims
   nothing about who sent the request; owner impersonation
   remains unsolved. */
#ifndef TC_SECURITY_EXPECT_HEADER_H
#define TC_SECURITY_EXPECT_HEADER_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries an Expect
   field this server must refuse with 417: an empty,
   duplicate, list, parameterised or unknown expectation.
   Absent, or exactly one "100-continue", is 0. len is the
   whole received request, need not be NUL-terminated; the
   header block end is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first), and with no terminator the
   whole buffer is treated as header block. NULL with
   len>0 is bad (unverifiable); NULL/empty is 0
   (request_line refuses an empty read first). */
int tc_security_expect_header_bad(const char *buf, size_t len);

/* 1 only if the header block carries exactly one legal
   "Expect: 100-continue" field, i.e. the client is
   actually waiting for the interim response. The token
   inside another field's value, a duplicate field, or a
   refused expectation never counts. Same buffer rules as
   tc_security_expect_header_bad. */
int tc_security_expect_continue(const char *buf, size_t len);

#endif
