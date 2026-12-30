#include "options_method.h"
#include <string.h>

int tc_api_is_options(const char *method){
  return method&&!strcmp(method,"OPTIONS");
}

int tc_api_options_allow_header(const char *allowed,
                                char *out, size_t cap){
  const char *line=NULL;
  size_t need;
  if(!out||cap==0) return 0;
  out[0]=0;
  if(!allowed) return 0;
  if(!strcmp(allowed,"GET"))
    line="Allow: GET, HEAD, OPTIONS\r\n";
  else if(!strcmp(allowed,"POST"))
    line="Allow: POST, OPTIONS\r\n";
  else return 0;
  need=strlen(line);
  if(cap<need+1) return 0;
  memcpy(out,line,need+1);
  return 1;
}
