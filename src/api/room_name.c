#include "room_name.h"
#include <string.h>

void tc_api_canonicalize_text(char *s){
  if(!s) return;
  for(unsigned char *p=(unsigned char*)s;*p;p++)
    if(*p<0x20||*p==0x7f) *p=' ';
}

int tc_api_valid_room_name(const char *s){
  if(!s) return 0;
  size_t n=strlen(s); if(!n||n>63) return 0;
  for(size_t i=0;i<n;i++){
    char c=s[i];
    if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_')) return 0;
  }
  return 1;
}
