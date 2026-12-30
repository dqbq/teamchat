#include "allow_header.h"

/* HTTP token characters (RFC 9110 tchar): the only bytes a
   method name may carry into a header value. CR, LF, colon,
   space and controls are excluded, which is what makes the
   formatted line injection-proof by construction. */
static int is_tchar(unsigned char c){
  if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9'))
    return 1;
  switch(c){
    case '!': case '#': case '$': case '%': case '&': case '\'':
    case '*': case '+': case '-': case '.': case '^': case '_':
    case '`': case '|': case '~':
      return 1;
    default:
      return 0;
  }
}

int tc_api_allow_header(const char *method, char *out, size_t cap){
  static const char prefix[]="Allow: ";
  size_t mlen=0, need, i;
  if(!out||cap==0) return 0;
  out[0]=0;
  if(!method||!method[0]) return 0;
  while(method[mlen]){
    if(mlen>=16||!is_tchar((unsigned char)method[mlen]))
      return 0;
    mlen++;
  }
  need=(sizeof prefix-1)+mlen+2; /* prefix + method + CRLF */
  if(cap<need+1) return 0;
  for(i=0;i<sizeof prefix-1;i++) out[i]=prefix[i];
  for(i=0;i<mlen;i++) out[sizeof prefix-1+i]=method[i];
  out[need-2]='\r';
  out[need-1]='\n';
  out[need]=0;
  return 1;
}

/* Full method list per primary method (api-15): the
   lines are constants, never built from caller bytes,
   so the fail-closed rule above holds by construction. */
static int method_is(const char *a, const char *b){
  size_t i=0;
  if(!a) return 0;
  while(a[i]&&a[i]==b[i]) i++;
  return a[i]==0&&b[i]==0;
}

int tc_api_allow_methods_header(const char *allowed,
                                char *out, size_t cap){
  const char *line=NULL;
  size_t need, i;
  if(!out||cap==0) return 0;
  out[0]=0;
  if(method_is(allowed,"GET"))
    line="Allow: GET, HEAD, OPTIONS\r\n";
  else if(method_is(allowed,"POST"))
    line="Allow: POST, OPTIONS\r\n";
  else return 0;
  need=0;
  while(line[need]) need++;
  if(cap<need+1) return 0;
  for(i=0;i<=need;i++) out[i]=line[i];
  return 1;
}
