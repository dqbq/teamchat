/* api module: judge the declared
   Signature request field
   (api-42), the message-signature
   value no earlier arm judged,
   after api-41 TE. Signature-
   Input (api-40) refuses the
   covered components and
   parameters of an HTTP Message
   Signature (RFC 9421), but the
   bare Signature companion --
   the field carrying the actual
   signature bytes, labelled per
   signature -- was left inert
   there on purpose: with no
   Signature-Input there are no
   parameters to verify with.
   That left a hole: a client
   sending Signature alone, or
   Signature beside a parameters
   field some other arm already
   refused, still had its
   signature value silently
   ignored and the request
   served as if the signature
   had been checked. This origin
   holds no signing keys,
   verifies no message signature
   and has no signed-request
   contract: a POST it serves
   lands a message on the word
   of the form fields alone. The
   truthful answer is 400 before
   the handler, and the client
   can resend unsigned, as every
   legal client here already
   does, without the field. No
   proxy in front stamps this
   field: the ngrok tunnels add
   forwarded-host fields, never
   a Signature, so refusing it
   cannot refuse the owner's
   own posts.

   Allowed shapes, deliberately
   narrow:
   - no Signature field at all
     (curl, agents and the PAGE
     fetch send none; only a
     signing client adds it);
   - an empty or OWS-only field,
     which carries no signature
     bytes to verify.
   Any non-empty value in any
   Signature field is refused,
   on any method: duplicate
   fields combine (RFC 9110
   5.3), so signature bytes in
   any of them declare a signed
   request, and a later empty
   value does not cancel them.
   The field name match is
   exact and case-insensitive,
   so a lookalike field
   (Signature2, X-Signature and
   the Signature-Input companion
   included) is inert here, as
   is a line inside a body;
   Signature-Input keeps its
   own api-40 refusal.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Verifying signatures
   is not in this slice. */
#ifndef TEAMCHAT_API_SIGNATURE_API42_H
#define TEAMCHAT_API_SIGNATURE_API42_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a
   non-empty Signature, a
   signed request this origin
   never verifies and must
   refuse 400. Absent or empty
   fields are 0. len need not be
   NUL-terminated; the header
   block end is located by byte
   scan (CRLFCRLF or LFLF,
   whichever ends first). NULL
   with len>0 is bad
   (unverifiable); NULL/empty buf
   is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_signature_bad_api42(
    const char *buf, size_t len);

#endif
