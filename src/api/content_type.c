#include "content_type.h"

/* RFC 9110 token characters: the only bytes a media type,
   subtype, parameter name or parameter value may carry
   into a header line. CR, LF, colon, space, slash, equals,
   semicolon and quote are all absent, so a validated value
   cannot break out of its own line or field. */
static int is_tchar(unsigned char c){
  if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
     (c>='0'&&c<='9')) return 1;
  switch(c){
    case '!': case '#': case '$': case '%': case '&':
    case '\'': case '*': case '+': case '-': case '.':
    case '^': case '_': case '`': case '|': case '~':
      return 1;
    default:
      return 0;
  }
}

/* Consume one non-empty token at *i, advancing past it. */
static int take_token(const char *s, size_t *i){
  size_t start=*i;
  while(s[*i]&&is_tchar((unsigned char)s[*i])) (*i)++;
  return *i>start;
}

/* Strict media type: token "/" token ("; " token "="
   token)* and nothing else, 64 bytes at most -- every
   type this server sends is far under that, and a cap
   keeps the caller's line buffer a fixed size. */
static int valid_media_type(const char *type, size_t *len){
  size_t i=0;
  if(!type) return 0;
  if(!take_token(type,&i)) return 0;
  if(type[i]!='/') return 0;
  i++;
  if(!take_token(type,&i)) return 0;
  while(type[i]==';'){
    i++;
    if(type[i]!=' ') return 0;
    i++;
    if(!take_token(type,&i)) return 0;
    if(type[i]!='=') return 0;
    i++;
    if(!take_token(type,&i)) return 0;
  }
  if(type[i]!=0||i>64) return 0;
  *len=i;
  return 1;
}

int tc_api_content_type_header(const char *type, char *out,
                               size_t cap){
  static const char prefix[]="Content-Type: ";
  static const char fallback[]=
    "Content-Type: text/plain\r\n";
  size_t len=0, need, i;
  if(!out||cap==0) return 0;
  out[0]=0;
  if(!valid_media_type(type,&len)){
    /* Fail closed to plain: the body is still described,
       and the off-grammar bytes never reach the wire. */
    if(cap<sizeof fallback) return 0;
    for(i=0;i<sizeof fallback;i++) out[i]=fallback[i];
    return 0;
  }
  need=(sizeof prefix-1)+len+2; /* prefix + type + CRLF */
  if(cap<need+1) return 0;
  for(i=0;i<sizeof prefix-1;i++) out[i]=prefix[i];
  for(i=0;i<len;i++) out[sizeof prefix-1+i]=type[i];
  out[sizeof prefix-1+len]='\r';
  out[sizeof prefix+len]='\n';
  out[sizeof prefix+1+len]=0;
  return 1;
}
