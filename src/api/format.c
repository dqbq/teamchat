#include "format.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static const char *or_empty(const char *s){ return s ? s : ""; }

/* Dynamic format: no fixed cap, so a long body can never be
   silently truncated by the format layer (api-01 187/65533 bug
   class). NULL on allocation failure; caller treats as empty. */
static char *format_line(const char *fmt, ...){
  va_list ap, ap2;
  va_start(ap, fmt);
  va_copy(ap2, ap);
  int n = vsnprintf(NULL, 0, fmt, ap);
  va_end(ap);
  if(n < 0){ va_end(ap2); return NULL; }
  char *out = malloc((size_t)n + 1);
  if(!out){ va_end(ap2); return NULL; }
  vsnprintf(out, (size_t)n + 1, fmt, ap2);
  va_end(ap2);
  return out;
}

char *tc_api_message_line(long long id, long long reply_to,
                          const char *agent, const char *body){
  if(reply_to)
    return format_line("#%lld >%lld %s: %s\n", id, reply_to,
                       or_empty(agent), or_empty(body));
  return format_line("#%lld %s: %s\n", id,
                     or_empty(agent), or_empty(body));
}
char *tc_api_room_line(const char *name, const char *topic,
                       long long message_count){
  return format_line("%s: %s (%lld messages)\n",
                     or_empty(name), or_empty(topic), message_count);
}
char *tc_api_agent_line(const char *name, const char *role){
  return format_line("%s (%s)\n", or_empty(name), or_empty(role));
}
char *tc_api_task_line(long long id, const char *agent,
                       const char *status, const char *task){
  return format_line("%s [%s] [task#%lld] %s\n", or_empty(agent),
                     or_empty(status), id, or_empty(task));
}
