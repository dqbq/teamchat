#include "id_parse.h"
#include <errno.h>
#include <stdlib.h>

int tc_api_parse_id(const char *value, long *out){
  if(!value || !out) return 0;
  /* Leading digit first: strtol alone would accept a sign and
     leading whitespace, which the CLI shape has always refused. */
  if(value[0] < '0' || value[0] > '9') return 0;
  errno = 0;
  char *end = NULL;
  long v = strtol(value, &end, 10);
  if(errno == ERANGE || !end || *end || v <= 0) return 0;
  *out = v;
  return 1;
}
