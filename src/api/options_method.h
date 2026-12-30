/* api module: OPTIONS method semantics (api-14).
   RFC 9110 9.3.7: OPTIONS asks what communication
   options the target resource supports, and a server
   SHOULD answer with an Allow header listing the
   methods valid for that resource. This server
   answered OPTIONS on every known route with 405,
   so a client could not discover the route's methods
   without provoking an error. This module owns only
   the method judgement; the Allow list bytes live in
   src/api/allow_header (api-15, one Allow truth for
   the OPTIONS and 405 replies alike), and the entry
   point keeps the route table and sends 200 with no
   body. Pure: no socket, no SQL, no env, no
   allocation. */
#ifndef TEAMCHAT_API_OPTIONS_METHOD_H
#define TEAMCHAT_API_OPTIONS_METHOD_H

/* 1 only for the exact, case-sensitive method
   "OPTIONS" (HTTP methods are case-sensitive,
   RFC 9110 9.1): "options", "OPTIONS " and
   "OPTIONSX" are other methods and keep their
   405/404. NULL is not OPTIONS. */
int tc_api_is_options(const char *method);

/* api-16: 1 only for the asterisk-form request
   "OPTIONS *" (RFC 9110 9.3.7), which asks for the
   server-wide options rather than one resource's.
   Exact on both halves: "options *", "OPTIONS **",
   "OPTIONS *?x" and "OPTIONS /*" are not it and
   keep their 404/405; NULL on either side is not
   it. The server Allow bytes live in
   src/api/allow_header. */
int tc_api_is_options_asterisk(const char *method,
                               const char *target);

#endif
