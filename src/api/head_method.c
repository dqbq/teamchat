#include "head_method.h"

int tc_api_is_head(const char *method){
  return method&&method[0]=='H'&&method[1]=='E'
      &&method[2]=='A'&&method[3]=='D'&&method[4]==0;
}

const char *tc_api_dispatch_method(const char *method){
  if(!method) return "";
  return tc_api_is_head(method)?"GET":method;
}
