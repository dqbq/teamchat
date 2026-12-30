#include "options_method.h"
#include <string.h>

int tc_api_is_options(const char *method){
  return method&&!strcmp(method,"OPTIONS");
}
