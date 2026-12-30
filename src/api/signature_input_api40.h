/* api module: judge the declared
   Signature-Input request field
   (api-40), the message-signature
   signal no earlier arm judged,
   after api-39 Early-Data.
   Content-Digest (api-27) and
   Want-Content-Digest (api-33)
   are refused, but Signature-
   Input was not: Signature-Input
   (RFC 9421) carries the covered
   components and parameters of an
   HTTP Message Signature, the
   field a verifier needs before
   it can check the companion
   Signature value at all. This
   origin holds no signing keys,
   verifies no message signature
   and has no signed-request
   contract: a POST it serves
   lands a message on the word
   of the form fields alone. Yet
   a declared Signature-Input was
   silently ignored and the
   request served as if a
   signature had been checked,
   giving the sender false
   assurance that only a verified
   request could land. The
   truthful answer is 400 before
   the handler, and the client
   can resend unsigned, as every
   legal client here already
   does, without the field.

   Allowed shapes, deliberately
   narrow:
   - no Signature-Input field at
     all (curl, agents and the
     PAGE fetch send none; only
     a signing client adds it);
   - an empty or OWS-only field,
     which declares no covered
     components and no signature
     parameters to verify.
   Any non-empty value in any
   Signature-Input field is
   refused, on any method:
   duplicate fields combine
   (RFC 9110 5.3), so parameters
   in any of them declare a
   signed request, and a later
   empty value does not cancel
   them. The field name match
   is exact and case-insensitive,
   so a lookalike field
   (Signature-Input2, X-Signature-
   Input and the bare Signature
   companion included) is inert,
   as is a line inside a body.
   Judging the bare Signature
   field is not this slice: with
   no Signature-Input there are
   no parameters to verify with,
   and this arm refuses the
   declaration that makes a
   signature claim readable.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Verifying signatures
   is not in this slice. */
#ifndef TEAMCHAT_API_SIGNATURE_INPUT_API40_H
#define TEAMCHAT_API_SIGNATURE_INPUT_API40_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a
   non-empty Signature-Input, a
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
int tc_api_signature_input_bad_api40(
    const char *buf, size_t len);

#endif
