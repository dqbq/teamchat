/* origin_guard: refuse a cross-site Origin on the public
   POST endpoint (security-10). Pure logic, no I/O, no
   allocation, mirroring expect_header and the header
   guards beside it.

   Why: POST /api/post is a CORS-simple request shape
   (urlencoded form fields, no custom header required),
   so any web page the owner merely visits could form-
   POST into this server from the owner's browser --
   claiming the owner name "you" or any engineer name,
   with an @brainGAS order attached -- and nothing
   judged where the request came from. Browsers always
   attach an Origin field to such a POST, and a cross-
   site form cannot forge or suppress it, so an Origin
   whose authority is not this request's own Host is
   proof the post was driven by another site.

   The only legal shapes: no Origin field at all (curl,
   the CLI, and non-browser agents send none, so owner
   and engineer tooling is untouched), or exactly one
   Origin that is a serialized origin -- "http://" or
   "https://" plus an authority, no path, query,
   fragment or userinfo -- whose authority equals the
   Host field ignoring ASCII case, one trailing dot on
   the hostname, and a scheme-default port (80/443)
   present on either side. An empty value, the opaque
   "null" origin, a duplicate field, a malformed value,
   or any other authority is refused. A same-origin
   PAGE fetch always satisfies this: its Origin host is
   the host it was served from, ngrok domain included.

   Scope is the header block only: the blank line ends
   it and the body is never scanned, so an "Origin:"
   line inside a posted body is inert. Wired only on
   POST /api/post; reads keep their existing contract.
   This is cross-site-drive refusal only -- a direct
   non-browser client can still claim any unreserved
   name, so owner impersonation remains unsolved and
   the owner token stays the gate for "you". */
#ifndef TC_SECURITY_ORIGIN_GUARD_H
#define TC_SECURITY_ORIGIN_GUARD_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries an Origin
   field this server must refuse on POST: empty, "null",
   duplicate, malformed, or an authority that is not the
   request's Host. Absent, or exactly one same-authority
   serialized origin, is 0. len is the whole received
   request, need not be NUL-terminated; the header block
   end is located by byte scan (CRLFCRLF or LFLF,
   whichever ends first), and with no terminator the
   whole buffer is treated as header block. NULL with
   len>0 is bad (unverifiable); NULL/empty is 0
   (request_line refuses an empty read first). */
int tc_security_origin_bad(const char *buf, size_t len);

#endif
