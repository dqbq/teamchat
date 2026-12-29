/* route_guard: exact-route + method verdicts for the HTTP boundary.
   Pure logic, no sockets/SQLite/allocation (security-02, reply to
   test-02 #597). Today the server prefix-matches paths and answers
   unknown routes with 200 "not found", so /api/roomsXYZ reaches the
   rooms handler and scanners/monitors read failure as success.
   This module is the one truth the wiring slice will consult:
   a target matches a route only when its path part equals the
   route byte for byte, and a known route with a wrong method is
   405, never a silent 200. */
#ifndef TC_SECURITY_ROUTE_GUARD_H
#define TC_SECURITY_ROUTE_GUARD_H

/* Verdicts double as the HTTP status the server should send. */
enum tc_security_route_verdict {
  TC_ROUTE_OK = 200,                 /* exact route, method allowed */
  TC_ROUTE_NOT_FOUND = 404,          /* no exact route match */
  TC_ROUTE_METHOD_NOT_ALLOWED = 405  /* exact route, wrong method */
};

/* 1 if target's path part (before '?') equals route exactly.
   Prefix/suffix/trailing-slash variants never match, so
   /api/roomsXYZ and /api/rooms/ do not reach the rooms handler.
   No percent-decoding: /api%2Frooms is a different path, not an
   alias. NULL/empty target or route, a route not starting with
   '/', or a '#' fragment / space / control byte in the path part
   all fail closed with 0. */
int tc_security_route_exact(const char *target, const char *route);

/* Full verdict for one route: NOT_FOUND when the path is not an
   exact match, METHOD_NOT_ALLOWED when it matches but method is
   not byte-identical to allowed_method (methods are case
   sensitive: "get" is not GET), otherwise OK. NULL method or
   allowed_method fails closed as METHOD_NOT_ALLOWED once the
   route itself matched. */
enum tc_security_route_verdict tc_security_route_check(
    const char *target, const char *route,
    const char *method, const char *allowed_method);

#endif
