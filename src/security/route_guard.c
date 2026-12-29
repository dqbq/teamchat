/* route_guard implementation: see route_guard.h. Fail closed on
   every malformed input; never decode, never prefix-match. */
#include "route_guard.h"

#include <string.h>

int tc_security_route_exact(const char *target, const char *route) {
  size_t route_len, path_len, i;

  if (!target || !route || route[0] != '/') return 0;
  route_len = strlen(route);
  if (route_len == 0) return 0;

  /* Path part ends at '?' (query) -- anything else, including a
     '#' fragment, belongs to the path and must match exactly. */
  path_len = strcspn(target, "?");
  if (path_len != route_len) return 0;

  for (i = 0; i < path_len; i++) {
    unsigned char c = (unsigned char)target[i];
    if (c <= ' ' || c == 0x7f || c == '#') return 0;
  }
  return memcmp(target, route, route_len) == 0;
}

enum tc_security_route_verdict tc_security_route_check(
    const char *target, const char *route,
    const char *method, const char *allowed_method) {
  if (!tc_security_route_exact(target, route))
    return TC_ROUTE_NOT_FOUND;
  if (!method || !allowed_method || strcmp(method, allowed_method) != 0)
    return TC_ROUTE_METHOD_NOT_ALLOWED;
  return TC_ROUTE_OK;
}
