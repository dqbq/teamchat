/* absolute_form_api17 implementation: see
   absolute_form_api17.h. Fail closed on every
   malformed input; never decode, never truncate. */
#include "absolute_form_api17.h"
#include <string.h>

static int lower(int c){
  return c>='A'&&c<='Z'?c+('a'-'A'):c;
}

/* Length of "http://" or "https://" at the start of
   target (scheme case-insensitive), else 0. */
static size_t scheme_len(const char *target){
  static const char *const schemes[]={"http://","https://"};
  for(size_t s=0;s<sizeof schemes/sizeof schemes[0];s++){
    size_t i=0;
    while(schemes[s][i]
          &&lower((unsigned char)target[i])==schemes[s][i])
      i++;
    if(!schemes[s][i]) return i;
  }
  return 0;
}

static int authority_char(unsigned char c){
  return (c>='A'&&c<='Z')||(c>='a'&&c<='z')
    ||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_'
    ||c=='~'||c=='%'||c==':'||c=='['||c==']';
}

int tc_api_absolute_form_path_api17(const char *target,
                                    char *out, size_t cap){
  if(out&&cap) out[0]=0;
  if(!target||!out||!cap) return 0;
  size_t sl=scheme_len(target);
  if(!sl) return 0;
  const char *auth=target+sl;
  size_t alen=0;
  while(auth[alen]&&auth[alen]!='/'&&auth[alen]!='?'){
    if(!authority_char((unsigned char)auth[alen]))
      return 0;
    alen++;
  }
  if(!alen) return 0; /* empty authority */
  const char *rest=auth+alen; /* "", "/path", "?query" */
  for(size_t i=0;rest[i];i++){
    unsigned char c=(unsigned char)rest[i];
    if(c<=' '||c==0x7f||c=='#'||c=='\\') return 0;
  }
  size_t rlen=strlen(rest);
  size_t need=(rest[0]=='/'?rlen:rlen+1)+1;
  if(need>cap) return 0; /* never a truncated path */
  size_t o=0;
  if(rest[0]!='/') out[o++]='/';
  memcpy(out+o,rest,rlen+1);
  return 1;
}
