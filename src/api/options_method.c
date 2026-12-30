#include "options_method.h"
#include <string.h>

int tc_api_is_options(const char *method){
  return method&&!strcmp(method,"OPTIONS");
}

int tc_api_is_options_asterisk(const char *method,
                               const char *target){
  return tc_api_is_options(method)&&target
    &&!strcmp(target,"*");
}
