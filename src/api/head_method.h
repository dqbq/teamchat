/* api module: HEAD method semantics (api-13).
   RFC 9110 9.3.2: HEAD is identical to GET except the
   server MUST NOT send content in the response, and a
   general-purpose server SHOULD support it. This server
   answered HEAD on every GET route with 405 Allow: GET,
   so curl -I, health checks and link previews could not
   probe the page or API without downloading bodies.
   This module owns only the method judgement: is this
   HEAD, and which method dispatch should treat it as.
   The entry point keeps the route table and the one
   body writer; it dispatches HEAD as GET and suppresses
   the body bytes while Content-Length keeps the length
   the GET body would have had. Pure: no socket, no
   SQL, no env, no allocation. */
#ifndef TEAMCHAT_API_HEAD_METHOD_H
#define TEAMCHAT_API_HEAD_METHOD_H

/* 1 only for the exact, case-sensitive method "HEAD"
   (HTTP methods are case-sensitive, RFC 9110 9.1):
   "head", "HEAD " and "HEADX" are other methods and
   keep their 405/404. NULL is not HEAD. */
int tc_api_is_head(const char *method);

/* The method the dispatch chain should route on:
   "GET" for HEAD, the method itself otherwise, ""
   for NULL -- so a HEAD request reaches exactly the
   GET handlers and a POST-only route still answers
   405 Allow: POST to it. */
const char *tc_api_dispatch_method(const char *method);

#endif
