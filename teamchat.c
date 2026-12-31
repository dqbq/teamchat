/* teamchat: agent team contribution system.
   C + SQLite. Isolated rooms where assigned subagents talk among
   themselves; every message, task and verdict is stored, so the
   team evolves from its own recorded history.
   Commands:
     teamchat init
     teamchat agent <name> <role>
     teamchat room <name> <topic>
     teamchat assign <room> <agent> <task...>
     teamchat post <room> <agent> [@replyid] <message...>
     teamchat read <room>
     teamchat agents | rooms | tasks <room> | evolve <room>
     teamchat agent-counts <agent>
     teamchat room-cursor <room>
     teamchat room-counts <room>
     teamchat doctor
     teamchat task-status <task-id> <assigned|working|blocked|done>
     teamchat search <room> <needle...>
     teamchat member-check <room> <agent>
     teamchat member-remove <room> <agent>
     teamchat replies <message-id>
     teamchat agent-rooms <agent>
     teamchat room-members <room>
     teamchat backup <dest>
     teamchat totals
     teamchat agent-tasks <agent>
     teamchat agent-messages <agent>
     teamchat message <message-id>
     teamchat room-activity
     teamchat task <task-id>
     teamchat room-show <room>
     teamchat agent-show <agent>
     teamchat version
   Database: $TEAMCHAT_DB or teamchat.db */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include "src/db/db.h"
#include "src/db/backup.h"
#include "src/db/index_guard.h"
#include "src/db/pragma_guard.h"
#include "src/db/notnull_guard.h"
#include "src/db/unique_guard.h"
#include "src/db/fk_guard.h"
#include "src/db/table_guard.h"
#include "src/db/default_guard.h"
#include "src/db/trigger_guard.h"
#include "src/db/extra_index_guard.h"
#include "src/db/view_guard.h"
#include "src/db/extra_table_guard.h"
#include "src/db/check_guard.h"
#include "src/db/generated_guard.h"
#include "src/db/conflict_guard.h"
#include "src/db/autoincrement_guard.h"
#include "src/db/strict_guard.h"
#include "src/db/deferrable_guard.h"
#include "src/db/collate_guard_db28.h"
#include "src/db/without_rowid_guard_db29.h"
#include "src/db/partial_index_guard_db30.h"
#include "src/db/desc_index_guard_db32.h"
#include "src/db/auto_vacuum_guard_db33.h"
#include "src/db/encoding_guard_db34.h"
#include "src/db/application_id_guard_db35.h"
#include "src/db/page_size_guard_db36.h"
#include "src/db/default_cache_size_guard_db37.h"
#include "src/db/schema_format_guard_db38.h"
#include "src/db/reserved_header_guard_db39.h"
#include "src/db/reserved_space_guard_db40.h"
#include "src/db/incremental_vacuum_guard_db41.h"
#include "src/db/stat_table_guard_db42.h"
#include "src/db/index_collate_guard_db43.h"
#include "src/db/pk_desc_guard_db44.h"
#include "src/db/extra_notnull_guard_db45.h"
#include "src/db/extra_default_guard_db46.h"
#include "src/db/nonpositive_id_guard_db47.h"
#include "src/db/text_storage_guard_db48.h"
#include "src/db/empty_payload_guard_db49.h"
#include "src/db/utf8_text_guard_db50.h"
#include "src/db/nul_text_guard_db51.h"
#include "src/db/control_text_guard_db52.h"
#include "src/db/created_stamp_guard_db53.h"
#include "src/db/task_status_guard_db54.h"
#include "src/db/future_created_guard_db55.h"
#include "src/db/created_order_guard_db56.h"
#include "src/db/created_parent_guard_db57.h"
#include "src/db/null_created_guard_db58.h"
#include "src/db/null_default_guard_db59.h"
#include "src/db/null_reference_guard_db60.h"
#include "src/db/c1_text_guard_db61.h"
#include "src/db/bidi_text_guard_db62.h"
#include "src/db/tag_text_guard_db63.h"
#include "src/db/noncharacter_text_guard_db64.h"
#include "src/db/private_use_text_guard_db65.h"
#include "src/db/zero_width_text_guard_db66.h"
#include "src/db/separator_text_guard_db67.h"
#include "src/db/replacement_text_guard_db69.h"
#include "src/db/invisible_operator_text_guard_db71.h"
#include "src/db/deprecated_format_text_guard_db72.h"
#include "src/db/object_replacement_text_guard_db73.h"
#include "src/db/soft_hyphen_text_guard_db74.h"
#include "src/db/grapheme_joiner_text_guard_db75.h"
#include "src/db/specials_unassigned_text_guard_db79.h"
#include "src/db/unassigned_format_text_guard_db80.h"
#include "src/db/shorthand_format_text_guard_db81.h"
#include "src/db/musical_format_text_guard_db82.h"
#include "src/db/egyptian_format_text_guard_db84.h"
#include "src/db/mongolian_format_text_guard_db87.h"
#include "src/db/arabic_format_text_guard_db89.h"
#include "src/db/arabic_currency_mark_text_guard_db90.h"
#include "src/db/arabic_end_of_ayah_text_guard_db91.h"
#include "src/db/syriac_abbreviation_text_guard_db95.h"
#include "src/db/brahmi_number_joiner_text_guard_db99.h"
#include "src/db/braille_blank_text_guard_db103.h"
#include "src/db/arabic_end_text_guard_db105.h"
#include "src/core/core.h"
#include "src/security/reply_integrity.h"
#include "teamchat.h" /* public facade (api-02: agent-counts) */
#include "src/api/format.h" /* api-02: room line single truth */
#include "src/api/id_parse.h" /* api-05: strict id parse single truth */

static sqlite3 *db;
static void die(const char *m){ fprintf(stderr,"error: %s: %s\n",m,sqlite3_errmsg(db)); exit(1); }
static sqlite3_stmt *prep(const char *sql){
  sqlite3_stmt *st; if(sqlite3_prepare_v2(db,sql,-1,&st,NULL)!=SQLITE_OK) die(sql); return st;
}
static char *join_args(int argc,char **argv,int from){
  size_t n=1; for(int i=from;i<argc;i++) n+=strlen(argv[i])+1;
  char *s=malloc(n); s[0]=0;
  for(int i=from;i<argc;i++){ if(i>from) strcat(s," "); strcat(s,argv[i]); }
  return s;
}
static void need_room_agent(const char *room,const char *agent,long *rid,long *aid){
  *rid=tc_room_id(db,room);
  *aid=tc_agent_id(db,agent);
  if(*rid<0){ fprintf(stderr,"error: no room %s\n",room); exit(1); }
  if(*aid<0){ fprintf(stderr,"error: no agent %s\n",agent); exit(1); }
}
/* arch-10: tc_task_get readback for task-status -- copies the
   borrowed status out of callback scope so the CLI can refuse
   to move an owner order (status "order" is a kind marker the
   server stamps on @brainGAS orders, not a lifecycle state). */
static int task_status_cb(void *ctx,const tc_task_view *t){
  snprintf((char *)ctx,64,"%s",t->status?t->status:"");
  return 0;
}
/* arch-06: search hit printer -- borrowed view, so print inside
   the callback in the same line shape `read` uses. api-01:
   `replies` reuses it, so a reply line is byte-shaped like the
   `read` line for the same message. */
static int search_cb(void *ctx,const tc_message_view *m){
  (void)ctx;
  if(m->reply_to) printf("%s | #%ld >%ld %s: %s\n",m->created,m->id,
                         m->reply_to,m->agent_name,m->body);
  else printf("%s | #%ld %s: %s\n",m->created,m->id,m->agent_name,m->body);
  return 0;
}
/* api-01: existence probe for `replies` -- tc_message_get needs a
   callback, but the CLI only wants its NOT_FOUND verdict, so the
   borrowed view is deliberately not printed or kept. */
static int exists_cb(void *ctx,const tc_message_view *m){
  (void)ctx; (void)m; return 0;
}
/* api-02: agent-rooms printer -- borrowed view, so format inside
   the callback through src/api/format, the same room line bytes
   `rooms` and /api/rooms emit; no second format string in CLI. */
static int agent_room_cb(void *ctx,const tc_room_view *r){
  (void)ctx;
  char *line=tc_api_room_line(r->name,r->topic,r->message_count);
  if(line){ fputs(line,stdout); free(line); }
  return 0;
}
/* api-03: room-members printer -- borrowed view, so format inside
   the callback through src/api/format, the same agent line bytes
   `agents` and /api/agents emit; no second format string in CLI. */
static int room_member_cb(void *ctx,const tc_member_view *m){
  (void)ctx;
  char *line=tc_api_agent_line(m->agent_name,m->role);
  if(line){ fputs(line,stdout); free(line); }
  return 0;
}
/* arch-02: agent-tasks printer -- borrowed view, so print
   inside the callback. The room id rides in the line because
   this listing crosses rooms, unlike `tasks <room>` where the
   room is the argument; status/task-id shape matches it. */
static int agent_task_cb(void *ctx,const tc_task_view *t){
  (void)ctx;
  printf("%s [room#%ld] [%s] [task#%ld] %s\n",t->agent_name,
         t->room_id,t->status,t->id,t->task);
  return 0;
}
/* arch-03: agent-messages printer -- borrowed view, so print
   inside the callback. Room id rides in the line because this
   listing crosses rooms, unlike `read <room>`; reply marker and
   timestamp shape match `read`/`search` for the same message. */
static int agent_message_cb(void *ctx,const tc_message_view *m){
  (void)ctx;
  if(m->reply_to) printf("%s | #%ld [room#%ld] >%ld %s: %s\n",
                         m->created,m->id,m->room_id,m->reply_to,
                         m->agent_name,m->body);
  else printf("%s | #%ld [room#%ld] %s: %s\n",m->created,m->id,
              m->room_id,m->agent_name,m->body);
  return 0;
}
/* api-01: message printer -- borrowed view, so format inside
   the callback through src/api/format, the same message line
   bytes /api/messages emits (reply_to preserved); the room id
   prefixes it because the caller named a message, not a room. */
static int message_show_cb(void *ctx,const tc_message_view *m){
  (void)ctx;
  char *line=tc_api_message_line(m->id,m->reply_to,
                                 m->agent_name,m->body);
  if(line){ printf("[room#%ld] %s",m->room_id,line); free(line); }
  return 0;
}
/* api-02: task printer -- borrowed view, so format inside
   the callback through src/api/format, the same task line
   bytes `tasks` / /api/tasks emit; the room id prefixes it
   because the caller named a task, not a room. */
static int task_show_cb(void *ctx,const tc_task_view *t){
  (void)ctx;
  char *line=tc_api_task_line(t->id,t->agent_name,t->status,t->task);
  if(line){ printf("[room#%ld] %s",t->room_id,line); free(line); }
  return 0;
}
/* api-04: agent-show printer -- borrowed view, so format inside
   the callback through src/api/format, the same agent line bytes
   `agents` and /api/agents emit; no second format string in CLI. */
static int agent_show_cb(void *ctx,const tc_agent_view *a){
  (void)ctx;
  char *line=tc_api_agent_line(a->name,a->role);
  if(line){ fputs(line,stdout); free(line); }
  return 0;
}
/* arch-04: room-activity printer -- borrowed view, so print
   inside the callback. Empty rooms carry last_message_id 0
   and print "latest none", never a fake author/timestamp. */
static int room_activity_cb(void *ctx,
                            const tc_room_activity_view *r){
  (void)ctx;
  if(r->last_message_id)
    printf("%s: %ld messages, latest #%ld by agent#%ld at %s\n",
           r->name,r->message_count,r->last_message_id,
           r->last_agent_id,r->last_created);
  else
    printf("%s: %ld messages, latest none\n",
           r->name,r->message_count);
  return 0;
}
/* db-01: doctor index verdict word -- PRESENT/MISSING/WRONG
   from the index guard, spelled for operators. */
static const char *index_word(int v){
  return v==TC_DB_INDEX_PRESENT?"present"
       : v==TC_DB_INDEX_WRONG?"wrong":"missing";
}
/* db-06: doctor not-null verdict word, same spelling. */
static const char *notnull_word(int v){
  return v==TC_DB_NOTNULL_PRESENT?"present"
       : v==TC_DB_NOTNULL_WRONG?"wrong":"missing";
}
/* db-07: doctor unique verdict word, same spelling. */
static const char *unique_word(int v){
  return v==TC_DB_UNIQUE_PRESENT?"present"
       : v==TC_DB_UNIQUE_WRONG?"wrong":"missing";
}
/* db-08: doctor foreign-key verdict word, same spelling. */
static const char *fk_word(int v){
  return v==TC_DB_FK_PRESENT?"present"
       : v==TC_DB_FK_WRONG?"wrong":"missing";
}
/* db-10: doctor table verdict word, same spelling. */
static const char *table_word(int v){
  return v==TC_DB_TABLE_PRESENT?"present"
       : v==TC_DB_TABLE_WRONG?"wrong":"missing";
}
/* db-11: doctor default verdict word, same spelling. */
static const char *default_word(int v){
  return v==TC_DB_DEFAULT_PRESENT?"present"
       : v==TC_DB_DEFAULT_WRONG?"wrong":"missing";
}
/* db-18: doctor trigger verdict word. The expected state
   is an absence, so CLEAN not PRESENT: "present" must
   never read as good news about a trigger. */
static const char *trigger_word(int v){
  return v==TC_DB_TRIGGER_CLEAN?"clean"
       : v==TC_DB_TRIGGER_WRONG?"wrong":"missing";
}
/* db-19: doctor extra-index verdict word, same absence
   spelling as triggers: CLEAN, never PRESENT. */
static const char *extra_index_word(int v){
  return v==TC_DB_EXTRA_INDEX_CLEAN?"clean"
       : v==TC_DB_EXTRA_INDEX_WRONG?"wrong":"missing";
}
/* db-22: doctor CHECK-constraint verdict word, same
   absence spelling as triggers: CLEAN, never PRESENT. */
static const char *check_word(int v){
  return v==TC_DB_CHECK_CLEAN?"clean"
       : v==TC_DB_CHECK_WRONG?"wrong":"missing";
}
/* db-23: doctor generated-column verdict word, same
   absence spelling as checks: CLEAN, never PRESENT. */
static const char *generated_word(int v){
  return v==TC_DB_GENERATED_CLEAN?"clean"
       : v==TC_DB_GENERATED_WRONG?"wrong":"missing";
}
/* db-24: doctor ON CONFLICT verdict word, same
   absence spelling as checks: CLEAN, never PRESENT. */
static const char *conflict_word(int v){
  return v==TC_DB_CONFLICT_CLEAN?"clean"
       : v==TC_DB_CONFLICT_WRONG?"wrong":"missing";
}
/* db-25: doctor AUTOINCREMENT verdict word, same
   absence spelling as checks: CLEAN, never PRESENT. */
static const char *autoincrement_word(int v){
  return v==TC_DB_AUTOINCREMENT_CLEAN?"clean"
       : v==TC_DB_AUTOINCREMENT_WRONG?"wrong":"missing";
}
/* db-26: doctor STRICT verdict word, same absence
   spelling as checks: CLEAN, never PRESENT. */
static const char *strict_word(int v){
  return v==TC_DB_STRICT_CLEAN?"clean"
       : v==TC_DB_STRICT_WRONG?"wrong":"missing";
}
/* db-27: doctor DEFERRABLE verdict word, same absence
   spelling as checks: CLEAN, never PRESENT. */
static const char *deferrable_word(int v){
  return v==TC_DB_DEFERRABLE_CLEAN?"clean"
       : v==TC_DB_DEFERRABLE_WRONG?"wrong":"missing";
}
/* db-28: doctor COLLATE verdict word, same absence
   spelling as checks: CLEAN, never PRESENT. */
static const char *collate_word(int v){
  return v==TC_DB_COLLATE_CLEAN?"clean"
       : v==TC_DB_COLLATE_WRONG?"wrong":"missing";
}
/* db-29: doctor WITHOUT ROWID verdict word, same
   absence spelling as collate: CLEAN, never
   PRESENT. */
static const char *without_rowid_word(int v){
  return v==TC_DB_WITHOUT_ROWID_CLEAN?"clean"
       : v==TC_DB_WITHOUT_ROWID_WRONG?"wrong":"missing";
}
/* db-30: doctor partial-index verdict word, same
   absence spelling as without-rowid: CLEAN, never
   PRESENT. */
static const char *partial_index_word(int v){
  return v==TC_DB_PARTIAL_INDEX_CLEAN?"clean"
       : v==TC_DB_PARTIAL_INDEX_WRONG?"wrong":"missing";
}
/* db-32: doctor DESC-index verdict word, same
   absence spelling as partial-index: CLEAN,
   never PRESENT. */
static const char *desc_index_word(int v){
  return v==TC_DB_DESC_INDEX_CLEAN?"clean"
       : v==TC_DB_DESC_INDEX_WRONG?"wrong":"missing";
}
/* db-43: doctor index-collate verdict word, same
   absence spelling as DESC-index: CLEAN, never
   PRESENT. */
static const char *index_collate_word(int v){
  return v==TC_DB_INDEX_COLLATE_CLEAN?"clean"
       : v==TC_DB_INDEX_COLLATE_WRONG?"wrong":"missing";
}
/* db-44: doctor pk-desc verdict word, same
   absence spelling as index-collate: CLEAN, never
   PRESENT. */
static const char *pk_desc_word(int v){
  return v==TC_DB_PK_DESC_CLEAN?"clean"
       : v==TC_DB_PK_DESC_WRONG?"wrong":"missing";
}
/* db-45: doctor extra-notnull verdict word, same
   absence spelling as pk-desc: CLEAN, never
   PRESENT. */
static const char *extra_notnull_word(int v){
  return v==TC_DB_EXTRA_NOTNULL_CLEAN?"clean"
       : v==TC_DB_EXTRA_NOTNULL_WRONG?"wrong":"missing";
}
/* db-46: doctor extra-default verdict word, same
   absence spelling as extra-notnull: CLEAN, never
   PRESENT. */
static const char *extra_default_word(int v){
  return v==TC_DB_EXTRA_DEFAULT_CLEAN?"clean"
       : v==TC_DB_EXTRA_DEFAULT_WRONG?"wrong":"missing";
}
/* db-47: doctor nonpositive-id verdict word, same
   absence spelling as extra-default: CLEAN, never
   PRESENT. */
static const char *nonpositive_id_word(int v){
  return v==TC_DB_NONPOSITIVE_ID_CLEAN?"clean"
       : v==TC_DB_NONPOSITIVE_ID_WRONG?"wrong":"missing";
}
/* db-48: doctor text-storage verdict word, same
   absence spelling as nonpositive-id: CLEAN, never
   PRESENT. */
static const char *text_storage_word(int v){
  return v==TC_DB_TEXT_STORAGE_CLEAN?"clean"
       : v==TC_DB_TEXT_STORAGE_WRONG?"wrong":"missing";
}
/* db-49: doctor empty-payload verdict word, same
   absence spelling as text-storage: CLEAN, never
   PRESENT. */
static const char *empty_payload_word(int v){
  return v==TC_DB_EMPTY_PAYLOAD_CLEAN?"clean"
       : v==TC_DB_EMPTY_PAYLOAD_WRONG?"wrong":"missing";
}
/* db-50: doctor utf8-text verdict word, same
   absence spelling as empty-payload: CLEAN, never
   PRESENT. */
static const char *utf8_text_word(int v){
  return v==TC_DB_UTF8_TEXT_CLEAN?"clean"
       : v==TC_DB_UTF8_TEXT_WRONG?"wrong":"missing";
}
/* db-51: doctor nul-text verdict word, same
   absence spelling as utf8-text: CLEAN, never
   PRESENT. */
static const char *nul_text_word(int v){
  return v==TC_DB_NUL_TEXT_CLEAN?"clean"
       : v==TC_DB_NUL_TEXT_WRONG?"wrong":"missing";
}
/* db-52: doctor control-text verdict word, same
   absence spelling as nul-text: CLEAN, never
   PRESENT. */
static const char *control_text_word(int v){
  return v==TC_DB_CONTROL_TEXT_CLEAN?"clean"
       : v==TC_DB_CONTROL_TEXT_WRONG?"wrong":"missing";
}
/* db-53: doctor created-stamp verdict word, same
   absence spelling as control-text: CLEAN, never
   PRESENT. */
static const char *created_stamp_word(int v){
  return v==TC_DB_CREATED_STAMP_CLEAN?"clean"
       : v==TC_DB_CREATED_STAMP_WRONG?"wrong":"missing";
}
/* db-54: doctor task-status verdict word, same
   absence spelling as created-stamp: CLEAN,
   never PRESENT. */
static const char *task_status_word(int v){
  return v==TC_DB_TASK_STATUS_CLEAN?"clean"
       : v==TC_DB_TASK_STATUS_WRONG?"wrong":"missing";
}
/* db-55: doctor future-created verdict word,
   same absence spelling as task-status:
   CLEAN, never PRESENT. */
static const char *future_created_word(int v){
  return v==TC_DB_FUTURE_CREATED_CLEAN?"clean"
       : v==TC_DB_FUTURE_CREATED_WRONG?"wrong":"missing";
}
/* db-56: doctor created-order verdict word,
   same absence spelling as future-created:
   CLEAN, never PRESENT. */
static const char *created_order_word(int v){
  return v==TC_DB_CREATED_ORDER_CLEAN?"clean"
       : v==TC_DB_CREATED_ORDER_WRONG?"wrong":"missing";
}
/* db-57: doctor created-parent verdict word,
   same absence spelling as created-order:
   CLEAN, never PRESENT. */
static const char *created_parent_word(int v){
  return v==TC_DB_CREATED_PARENT_CLEAN?"clean"
       : v==TC_DB_CREATED_PARENT_WRONG?"wrong":"missing";
}
/* db-58: doctor null-created verdict word,
   same absence spelling as created-parent:
   CLEAN, never PRESENT. */
static const char *null_created_word(int v){
  return v==TC_DB_NULL_CREATED_CLEAN?"clean"
       : v==TC_DB_NULL_CREATED_WRONG?"wrong":"missing";
}
/* db-59: doctor null-default verdict word, same
   absence spelling as null-created: CLEAN,
   never PRESENT. */
static const char *null_default_word(int v){
  return v==TC_DB_NULL_DEFAULT_CLEAN?"clean"
       : v==TC_DB_NULL_DEFAULT_WRONG?"wrong":"missing";
}
/* db-60: doctor null-reference verdict word,
   same absence spelling as null-default:
   CLEAN, never PRESENT. */
static const char *null_reference_word(int v){
  return v==TC_DB_NULL_REFERENCE_CLEAN?"clean"
       : v==TC_DB_NULL_REFERENCE_WRONG?"wrong":"missing";
}
/* db-61: doctor c1-text verdict word, same
   absence spelling as null-reference:
   CLEAN, never PRESENT. */
static const char *c1_text_word(int v){
  return v==TC_DB_C1_TEXT_CLEAN?"clean"
       : v==TC_DB_C1_TEXT_WRONG?"wrong":"missing";
}
/* db-62: doctor bidi-text verdict word, same
   absence spelling as c1-text:
   CLEAN, never PRESENT. */
static const char *bidi_text_word(int v){
  return v==TC_DB_BIDI_TEXT_CLEAN?"clean"
       : v==TC_DB_BIDI_TEXT_WRONG?"wrong":"missing";
}
/* db-63: doctor tag-text verdict word, same
   absence spelling as bidi-text:
   CLEAN, never PRESENT. */
static const char *tag_text_word(int v){
  return v==TC_DB_TAG_TEXT_CLEAN?"clean"
       : v==TC_DB_TAG_TEXT_WRONG?"wrong":"missing";
}
/* db-64: doctor noncharacter-text verdict word,
   same absence spelling as tag-text: CLEAN,
   never PRESENT. */
static const char *noncharacter_text_word(int v){
  return v==TC_DB_NONCHARACTER_TEXT_CLEAN?"clean"
       : v==TC_DB_NONCHARACTER_TEXT_WRONG?"wrong":"missing";
}
/* db-65: doctor private-use-text verdict word,
   same absence spelling as noncharacter-text:
   CLEAN, never PRESENT. */
static const char *private_use_text_word(int v){
  return v==TC_DB_PRIVATE_USE_TEXT_CLEAN?"clean"
       : v==TC_DB_PRIVATE_USE_TEXT_WRONG?"wrong":"missing";
}
/* db-66: doctor zero-width-text verdict word,
   same absence spelling as private-use-text:
   CLEAN, never PRESENT. */
static const char *zero_width_text_word(int v){
  return v==TC_DB_ZERO_WIDTH_TEXT_CLEAN?"clean"
       : v==TC_DB_ZERO_WIDTH_TEXT_WRONG?"wrong":"missing";
}
/* db-67: doctor separator-text verdict word,
   same absence spelling as zero-width-text:
   CLEAN, never PRESENT. */
static const char *separator_text_word(int v){
  return v==TC_DB_SEPARATOR_TEXT_CLEAN?"clean"
       : v==TC_DB_SEPARATOR_TEXT_WRONG?"wrong":"missing";
}
/* db-69: doctor replacement-text verdict word,
   same absence spelling as separator-text:
   CLEAN, never PRESENT. */
static const char *replacement_text_word(int v){
  return v==TC_DB_REPLACEMENT_TEXT_CLEAN?"clean"
       : v==TC_DB_REPLACEMENT_TEXT_WRONG?"wrong":"missing";
}
/* db-71: doctor invisible-operator-text
   verdict word, same absence spelling
   as replacement-text: CLEAN, never
   PRESENT. */
static const char *invisible_operator_text_word(int v){
  return v==TC_DB_INVISIBLE_OPERATOR_TEXT_CLEAN?"clean"
       : v==TC_DB_INVISIBLE_OPERATOR_TEXT_WRONG?"wrong":"missing";
}
/* db-72: doctor deprecated-format-text
   verdict word, same absence spelling
   as invisible-operator-text: CLEAN,
   never PRESENT. */
static const char *deprecated_format_text_word(int v){
  return v==TC_DB_DEPRECATED_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_DEPRECATED_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-73: doctor object-replacement-text
   verdict word, same absence spelling
   as deprecated-format-text: CLEAN,
   never PRESENT. */
static const char *object_replacement_text_word(int v){
  return v==TC_DB_OBJECT_REPLACEMENT_TEXT_CLEAN?"clean"
       : v==TC_DB_OBJECT_REPLACEMENT_TEXT_WRONG?"wrong":"missing";
}
/* db-74: doctor soft-hyphen-text
   verdict word, same absence spelling
   as object-replacement-text: CLEAN,
   never PRESENT. */
static const char *soft_hyphen_text_word(int v){
  return v==TC_DB_SOFT_HYPHEN_TEXT_CLEAN?"clean"
       : v==TC_DB_SOFT_HYPHEN_TEXT_WRONG?"wrong":"missing";
}
/* db-75: doctor grapheme-joiner-text
   verdict word, same absence spelling
   as soft-hyphen-text: CLEAN,
   never PRESENT. */
static const char *grapheme_joiner_text_word(int v){
  return v==TC_DB_GRAPHEME_JOINER_TEXT_CLEAN?"clean"
       : v==TC_DB_GRAPHEME_JOINER_TEXT_WRONG?"wrong":"missing";
}
/* db-79: doctor specials-unassigned-text
   verdict word, same absence spelling
   as grapheme-joiner-text: CLEAN,
   never PRESENT. */
static const char *specials_unassigned_text_word(int v){
  return v==TC_DB_SPECIALS_UNASSIGNED_TEXT_CLEAN?"clean"
       : v==TC_DB_SPECIALS_UNASSIGNED_TEXT_WRONG?"wrong":"missing";
}
/* db-80: doctor unassigned-format-text
   verdict word, same absence spelling
   as specials-unassigned-text: CLEAN,
   never PRESENT. */
static const char *unassigned_format_text_word(int v){
  return v==TC_DB_UNASSIGNED_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_UNASSIGNED_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-81: doctor shorthand-format-text
   verdict word, same absence spelling
   as unassigned-format-text: CLEAN,
   never PRESENT. */
static const char *shorthand_format_text_word(int v){
  return v==TC_DB_SHORTHAND_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_SHORTHAND_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-82: doctor musical-format-text
   verdict word, same absence spelling
   as shorthand-format-text: CLEAN,
   never PRESENT. */
static const char *musical_format_text_word(int v){
  return v==TC_DB_MUSICAL_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_MUSICAL_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-84: doctor egyptian-format-text
   verdict word, same absence spelling
   as musical-format-text: CLEAN,
   never PRESENT. */
static const char *egyptian_format_text_word(int v){
  return v==TC_DB_EGYPTIAN_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_EGYPTIAN_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-87: doctor mongolian-format-text
   verdict word, same absence spelling
   as egyptian-format-text: CLEAN,
   never PRESENT. */
static const char *mongolian_format_text_word(int v){
  return v==TC_DB_MONGOLIAN_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_MONGOLIAN_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-89: doctor arabic-format-text
   verdict word, same absence spelling
   as mongolian-format-text: CLEAN,
   never PRESENT. */
static const char *arabic_format_text_word(int v){
  return v==TC_DB_ARABIC_FORMAT_TEXT_CLEAN?"clean"
       : v==TC_DB_ARABIC_FORMAT_TEXT_WRONG?"wrong":"missing";
}
/* db-90: doctor arabic-currency-mark-text
   verdict word, same absence spelling
   as arabic-format-text: CLEAN,
   never PRESENT. */
static const char *arabic_currency_mark_text_word(int v){
  return v==TC_DB_ARABIC_CURRENCY_MARK_TEXT_CLEAN?"clean"
       : v==TC_DB_ARABIC_CURRENCY_MARK_TEXT_WRONG?"wrong":"missing";
}
/* db-91: doctor arabic-end-of-ayah-text
   verdict word, same absence spelling
   as arabic-currency-mark-text: CLEAN,
   never PRESENT. */
static const char *arabic_end_of_ayah_text_word(int v){
  return v==TC_DB_ARABIC_END_OF_AYAH_TEXT_CLEAN?"clean"
       : v==TC_DB_ARABIC_END_OF_AYAH_TEXT_WRONG?"wrong":"missing";
}
/* db-95: doctor syriac-abbreviation-text
   verdict word, same absence spelling
   as arabic-end-of-ayah-text: CLEAN,
   never PRESENT. */
static const char *syriac_abbreviation_text_word(int v){
  return v==TC_DB_SYRIAC_ABBREVIATION_TEXT_CLEAN?"clean"
       : v==TC_DB_SYRIAC_ABBREVIATION_TEXT_WRONG?"wrong":"missing";
}
/* db-99: doctor brahmi-number-joiner-text
   verdict word, same absence spelling
   as syriac-abbreviation-text: CLEAN,
   never PRESENT. */
static const char *brahmi_number_joiner_text_word(int v){
  return v==TC_DB_BRAHMI_NUMBER_JOINER_TEXT_CLEAN?"clean"
       : v==TC_DB_BRAHMI_NUMBER_JOINER_TEXT_WRONG?"wrong":"missing";
}
/* db-103: doctor braille-blank-text
   verdict word, same absence spelling
   as brahmi-number-joiner-text: CLEAN,
   never PRESENT. */
static const char *braille_blank_text_word(int v){
  return v==TC_DB_BRAILLE_BLANK_TEXT_CLEAN?"clean"
       : v==TC_DB_BRAILLE_BLANK_TEXT_WRONG?"wrong":"missing";
}
/* db-105: doctor arabic-end-text
   verdict word, same absence spelling
   as braille-blank-text: CLEAN,
   never PRESENT. */
static const char *arabic_end_text_word(int v){
  return v==TC_DB_ARABIC_END_TEXT_CLEAN?"clean"
       : v==TC_DB_ARABIC_END_TEXT_WRONG?"wrong":"missing";
}
/* db-33: doctor auto-vacuum mode word. */
static const char *auto_vacuum_word(int v){
  return v==TC_DB_AUTO_VACUUM_NONE?"none"
       : v==TC_DB_AUTO_VACUUM_FULL?"full"
       : v==TC_DB_AUTO_VACUUM_INCREMENTAL
           ?"incremental":"unknown";
}
int main(int argc,char **argv){
  /* arch-05: version is answered from the public facade
     (tc_version_string) BEFORE any database open: asking a
     shipped binary which library it carries must not create
     or migrate a database as a side effect, and must still
     work when TEAMCHAT_DB points somewhere unwritable.
     Strict no-argument parsing, totals shape. */
  if(argc>=2&&!strcmp(argv[1],"version")){
    if(argc!=2){
      fprintf(stderr,"usage: teamchat version\n"); return 1;
    }
    printf("teamchat %s\n",tc_version_string());
    return 0;
  }
  const char *path=getenv("TEAMCHAT_DB"); if(!path||!*path) path="teamchat.db";
  if(tc_db_open(path,&db)!=0) die("open");
  if(argc<2){ fprintf(stderr,"usage: teamchat init|agent|room|assign|post|read|agents|rooms|tasks|evolve|agent-counts|room-cursor|room-counts|doctor|task-status|search|member-check|member-remove|replies|agent-rooms|room-members|backup|totals|agent-tasks|agent-messages|message|room-activity|task|room-show|agent-show|version ...\n"); return 1; }
  const char *cmd=argv[1];
  if(!strcmp(cmd,"init")){ printf("database ready: %s\n",path); }
  else if(!strcmp(cmd,"agent")&&argc>=4){
    tc_ensure_agent(db,argv[2],argv[3]);
    printf("agent %s (%s)\n",argv[2],argv[3]);
  }
  else if(!strcmp(cmd,"room")&&argc>=4){
    char *topic=join_args(argc,argv,3);
    tc_ensure_room(db,argv[2],topic);
    printf("room %s: %s\n",argv[2],topic); free(topic);
  }
  else if(!strcmp(cmd,"assign")&&argc>=5){
    long rid,aid; need_room_agent(argv[2],argv[3],&rid,&aid);
    char *task=join_args(argc,argv,4);
    tc_assign(db,rid,aid,task);
    printf("assigned %s -> %s: %s\n",argv[3],argv[2],task); free(task);
  }
  else if(!strcmp(cmd,"post")&&argc>=5){
    long rid,aid; need_room_agent(argv[2],argv[3],&rid,&aid);
    if(!tc_is_member(db,rid,aid)){ fprintf(stderr,"error: %s is not assigned to isolated room %s\n",argv[3],argv[2]); return 1; }
    long reply_to=0; int from=4;
    if(argv[4][0]=='@'&&argv[4][1]){
      /* security-02: strict @id parse; "@123junk" is not a reply
         to 123, it neutralises to an unthreaded post. */
      tc_security_reply_parse(argv[4]+1,&reply_to); from=5; }
    if(from>=argc){ fprintf(stderr,"error: empty message\n"); return 1; }
    char *body=join_args(argc,argv,from);
    long mid=tc_post(db,rid,aid,body,reply_to);
    printf("[%s] #%ld%s %s: %s\n",argv[2],mid,
      reply_to?" (reply)":"",argv[3],body); free(body);
  }
  else if(!strcmp(cmd,"read")&&argc>=3){
    long rid=tc_room_id(db,argv[2]);
    if(rid<0){ fprintf(stderr,"error: no room %s\n",argv[2]); return 1; }
    sqlite3_stmt *st=prep("SELECT a.name,m.body,m.created,m.id,COALESCE(m.reply_to,0) FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? ORDER BY m.id");
    sqlite3_bind_int64(st,1,rid);
    while(sqlite3_step(st)==SQLITE_ROW){
      long long rt=sqlite3_column_int64(st,4);
      if(rt) printf("%s | #%lld >%lld %s: %s\n",sqlite3_column_text(st,2),sqlite3_column_int64(st,3),rt,sqlite3_column_text(st,0),sqlite3_column_text(st,1));
      else printf("%s | #%lld %s: %s\n",sqlite3_column_text(st,2),sqlite3_column_int64(st,3),sqlite3_column_text(st,0),sqlite3_column_text(st,1));
    }
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"agents")){
    sqlite3_stmt *st=prep("SELECT name,role FROM agents ORDER BY id");
    while(sqlite3_step(st)==SQLITE_ROW) printf("%s (%s)\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"rooms")){
    sqlite3_stmt *st=prep("SELECT r.name,r.topic,(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) FROM rooms r ORDER BY r.id");
    while(sqlite3_step(st)==SQLITE_ROW) printf("%s: %s (%lld messages)\n",sqlite3_column_text(st,0),sqlite3_column_text(st,1),sqlite3_column_int64(st,2));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"tasks")&&argc>=3){
    long rid=tc_room_id(db,argv[2]);
    sqlite3_stmt *st=prep("SELECT a.name,t.task,t.status,t.id FROM tasks t JOIN agents a ON a.id=t.agent_id WHERE t.room_id=? ORDER BY t.id");
    sqlite3_bind_int64(st,1,rid);
    while(sqlite3_step(st)==SQLITE_ROW) printf("%s [%s] [task#%lld] %s\n",sqlite3_column_text(st,0),sqlite3_column_text(st,2),sqlite3_column_int64(st,3),sqlite3_column_text(st,1));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"evolve")&&argc>=3){
    /* Evolution summary: what the team said, who contributed most,
       which tasks stand. History is the substrate of evolution. */
    long rid=tc_room_id(db,argv[2]);
    if(rid<0){ fprintf(stderr,"error: no room %s\n",argv[2]); return 1; }
    sqlite3_stmt *st=prep("SELECT a.name,COUNT(m.id),COALESCE(SUM(LENGTH(m.body)),0) FROM members mb JOIN agents a ON a.id=mb.agent_id LEFT JOIN messages m ON m.room_id=mb.room_id AND m.agent_id=a.id WHERE mb.room_id=? GROUP BY a.name ORDER BY COUNT(m.id) DESC");
    sqlite3_bind_int64(st,1,rid);
    printf("evolution report: room %s\n",argv[2]);
    while(sqlite3_step(st)==SQLITE_ROW)
      printf("  %s: %lld messages, %lld chars contributed\n",sqlite3_column_text(st,0),sqlite3_column_int64(st,1),sqlite3_column_int64(st,2));
    sqlite3_finalize(st);
  }
  else if(!strcmp(cmd,"agent-counts")&&argc>=3){
    /* api-02: first CLI wiring of the public facade -- tc_count_agent
       (0.14.0, arch-02 #769) through tc_open/tc_agent_id_of, so the
       shipped CLI proves the library path instead of raw SQL. The
       facade counts an unknown id as zeros; the CLI names an agent,
       so an unknown name fails like every other CLI command. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long aid=0;
    if(tc_agent_id_of(h,argv[2],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_agent_counts c;
    tc_error e=tc_count_agent(h,aid,&c);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: counts: %s\n",tc_strerror(e)); return 1; }
    printf("%s: %ld messages, %ld tasks, %ld rooms\n",
           argv[2],c.messages,c.tasks,c.rooms);
  }
  else if(!strcmp(cmd,"room-cursor")&&argc>=3){
    /* arch-06: CLI wiring of tc_latest_message_id (0.16.0, db-01
       #818) through tc_open/tc_room_id_of, api-02 agent-counts
       pattern: the facade answers 0 for an unknown room id, but
       the CLI names a room, so an unknown name fails like every
       other CLI command; an existing empty room prints cursor 0,
       a valid since_id for tc_messages_since. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long rid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]); tc_close(h); return 1;
    }
    long latest=0;
    tc_error e=tc_latest_message_id(h,rid,&latest);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: cursor: %s\n",tc_strerror(e)); return 1; }
    printf("%s: latest #%ld\n",argv[2],latest);
  }
  else if(!strcmp(cmd,"room-counts")&&argc>=3){
    /* arch-07: CLI wiring of tc_count_room (arch-05), the room
       mirror of api-02 agent-counts -- counts were facade-only,
       so a room load check still needed raw SQL. Same pattern:
       facade counts an unknown id as zeros, but the CLI names a
       room, so an unknown name fails like every other CLI
       command; an existing empty room prints zeros. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long rid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_room_counts c;
    tc_error e=tc_count_room(h,rid,&c);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: counts: %s\n",tc_strerror(e)); return 1; }
    printf("%s: %ld messages, %ld tasks, %ld members\n",
           argv[2],c.messages,c.tasks,c.members);
  }
  else if(!strcmp(cmd,"doctor")){
    /* arch-03: CLI wiring of tc_db_integrity_check (db-02) +
       tc_db_orphan_check (arch-05), the two read-only audits that
       were facade-only: proven by header_test.c but unreachable
       from the shipped CLI, so an operator checking a live
       database still needed raw SQL. Same tc_open pattern as
       agent-counts/room-cursor. Repairs nothing; exit status is
       the verdict (0 healthy, 1 unhealthy) so scripts and the
       supervisor can gate on it without parsing the lines. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    tc_db_integrity integ; tc_db_orphans orph;
    tc_error e=tc_db_integrity_check(h,&integ);
    if(e==TC_OK) e=tc_db_orphan_check(h,&orph);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: doctor: %s\n",tc_strerror(e)); return 1; }
    /* db-01: index + pragma guards join doctor. Both modules
       were module-tested only, so doctor could call a database
       healthy while a required index was a wrong-column/unique
       impostor (CREATE INDEX IF NOT EXISTS in db.c keeps it
       forever; a merely dropped index self-heals on open and
       honestly reports present) or while the shipped connection
       ran weaker pragmas than db.c intends (foreign_keys off,
       no busy wait -- the config that lets orphan rows in).
       Read-only like the audits above: doctor reports, the
       operator repairs. db-06: the not-null guard (db-05)
       joins them -- a pre-existing table declaring a payload
       column nullable is kept forever by CREATE TABLE IF NOT
       EXISTS, so doctor must not call it healthy while a NULL
       role/topic/task/body can land unnamed. db-07: the
        unique guard (db-03) joins them -- a pre-existing
        agents/rooms table without the name UNIQUE NOT NULL
        identity is likewise kept forever, so doctor must not
        call it healthy while duplicate names can land and
        name lookups pick an arbitrary row. db-08: the fk
        guard (db-02) joins them -- doctor already counts
        fk_violations, but a pre-existing members/tasks/
        messages table declared without the REFERENCES
        rooms(id)/agents(id) clauses is likewise kept
        forever, foreign_keys=ON then enforces nothing, and
        orphan rows land freely while the violation count
        stays zero; doctor must not call that healthy. db-10:
        the table guard (db-01) joins them -- it was still
        module-tested only, so a pre-existing
        table with wrong/extra/missing columns, wrong declared
        types, or a wrong primary key (likewise kept forever by
        CREATE TABLE IF NOT EXISTS, and invisible to the guards
        above, which each check one facet) could still read
        healthy until a query selecting a missing column failed
        as scattered storage errors; doctor must name the table
        instead. db-11: the default guard (db-04) joins them --
        it was likewise module-tested only, and the table guard
        checks column name/type/pk but not declared defaults, so
        a pre-existing table missing a DEFAULT db.c relies on
        (created CURRENT_TIMESTAMP, tasks.status 'assigned',
        messages.reply_to 0) is kept forever by CREATE TABLE IF
        NOT EXISTS and inserts NULL timestamps/status/reply_to
        while every guard above reads clean; doctor must name
        the column instead. db-18: the trigger guard joins
        them -- db.c creates no triggers, so a hand-added
        persistent trigger on a canonical table rewrites or
        rejects writes while every facet above reads clean;
        doctor must name the table instead of calling that
        healthy. db-19: the extra-index guard joins
        them -- the index guard proves the three indexes
        db.c creates, but a hand-added UNIQUE index on
        messages(body) or an extra UNIQUE constraint's
        autoindex passes every facet above while duplicate
        writes fail; doctor must name the table instead.
        db-20: the view guard joins them -- db.c creates
        no views, so a hand-added persistent view over the
        canonical tables (optionally carrying an INSTEAD OF
        trigger the trigger guard never sees) passes every
        facet above; doctor must count it instead. db-21:
        the extra-table guard joins them -- the table
        guard proves the canonical five exact but counts
        no sixth, so a hand-added persistent table (a
        shadow copy of messages, say) passes every facet
        above; doctor must count it instead. db-22: the
        check guard joins them -- db.c declares no CHECK
        constraint, so a hand-added one on a canonical
        table (a body length cap, say) passes every facet
        above while legitimate writes fail; doctor must
        name the table instead. db-23: the generated
        guard joins them -- db.c declares no GENERATED
        column and table_info hides one, so a hand-added
        generated column passes every facet above while
        SELECT * grows; doctor must name it instead.
        db-24: the conflict guard joins them -- db.c
        declares no ON CONFLICT clause, so a hand-added
        REPLACE/IGNORE clause passes every facet above
        while duplicate writes silently delete or drop
        rows; doctor must name it instead. db-25: the
        autoincrement guard joins them -- db.c declares
        plain INTEGER PRIMARY KEY ids, so a hand-added
        AUTOINCREMENT passes every facet above (the
        extra-table guard excludes its sqlite_sequence)
        while id allocation silently changes; doctor
        must name it instead. db-26: the strict guard
        joins them -- db.c declares no STRICT table
        option, so a hand-added STRICT passes every
        facet above while type-affinity writes start
        failing; doctor must name it instead. db-27: the
        deferrable guard joins them -- db.c declares
        no DEFERRABLE clause, so a hand-added one
        passes every facet above while orphan writes
        only fail at COMMIT; doctor must name it
        instead. db-28: the collate guard joins
        them -- db.c declares no COLLATE clause, so
        a hand-added COLLATE NOCASE passes every
        facet above while text equality silently
        becomes case-insensitive; doctor must name
        it instead. db-29: the without-rowid guard
        joins them -- db.c declares ordinary rowid
        tables, so a hand-added WITHOUT ROWID
        passes every facet above while the rowid
        and NULL-id auto-assign silently vanish;
        doctor must name it instead. db-30: the
        partial-index guard joins them -- db.c
        declares its three indexes plain, so a
        hand-added WHERE predicate passes every
        facet above while the planner silently
        falls back to full table scans; doctor
        must name it instead. db-32: the
        DESC-index guard joins them -- db.c
        declares its three indexes ascending, so
        a hand-added DESC key passes every facet
        above while the stored key order drifts
        from the declared listing order; doctor
        must name it instead. db-33: the
        auto-vacuum guard joins them -- db.c
        never sets auto_vacuum, so a database
        hand-converted to FULL/INCREMENTAL
        passes every facet above while its
        storage behaviour silently changes;
        doctor must name it instead. db-34: the
        encoding guard joins them -- db.c never
        sets encoding, so a database created as
        UTF-16le/be passes every facet above
        while its stored text silently changes
        form; doctor must name it instead.
        db-35: the application-id guard joins
        them -- db.c never sets application_id,
        so a file stamped by another
        application passes every facet above
        while its identity claims a foreign
        owner; doctor must name it instead.
        db-36: the page-size guard joins
        them -- db.c never sets page_size,
        so a file created at another page
        size passes every facet above while
        its storage layout differs from any
        database db.c creates; doctor must
        name it instead. db-37: the default-
        cache-size guard joins them -- db.c
        never sets default_cache_size, so a
        file another tool stamped with a
        suggested cache size passes every
        facet above while carrying a foreign
        header stamp; doctor must name it
        instead. db-38: the schema-format
        guard joins them -- db.c never sets
        legacy_file_format, so a file created
        in legacy schema format passes every
        facet above while its stored schema
        semantics differ from any database
        db.c creates; doctor must name it
        instead. db-39: the reserved-header
        guard joins them -- header bytes
        72..91 must be zero, so a file
        another tool stamped in the reserved
        space passes every facet above while
        carrying bytes no teamchat database
        carries; doctor must name it
        instead. db-40: the reserved-
        space guard joins them -- header
        byte 20 must be zero, so a file
        created for an extension this
        binary does not load passes every
        facet above while reserving page
        bytes no teamchat database
        reserves; doctor must name it
        instead. db-41: the incremental-
        vacuum guard joins them -- header
        bytes 64..67 must be zero, so a
        file stamped with a lone
        incremental-vacuum flag passes
        every facet above (the db-33
        pragma derives from the largest-
        root field) while claiming a
        vacuum mode db.c never enables;
        doctor must name it instead.
        db-42: the stat-table guard
        joins them -- no sqlite_stat1 /
        sqlite_stat4 table may exist,
        so a file another tool ran
        ANALYZE on passes every facet
        above (the extra-table guard
        excludes every sqlite_* table)
        while stale statistics steer
        the planner; doctor must name
        it instead. db-43: the
        index-collate guard joins them
        -- every canonical index key
        compares BINARY, so an index
        hand-recreated with a COLLATE
        key passes every facet above
        (the collate guard scans only
        CREATE TABLE text) while its
        keys compare under a sequence
        db.c never declared; doctor
        must name it instead. db-44:
        the pk-desc guard joins them
        -- the members composite
        PRIMARY KEY stores ascending,
        so a members table rebuilt
        with PRIMARY KEY(room_id DESC,
        agent_id) passes every facet
        above (DESC guard scopes named
        indexes, extra-index consumes
        the pk autoindex by column
        names) while its key stores
        descending; doctor must name
        it instead. db-45: the
        extra-notnull guard joins them
        -- only six columns carry NOT
        NULL, so a table rebuilt with
        an extra NOT NULL on a column
        db.c declares nullable passes
        every facet above (table guard
        ignores table_info's notnull
        flag, notnull guard scopes its
        four payload columns) while
        its schema silently tightens;
        doctor must name it instead. */
    tc_db_index_guard idx; tc_db_pragma_guard prag;
    tc_db_notnull_guard nn; tc_db_unique_guard uq;
    tc_db_fk_guard fk; tc_db_table_guard tbl;
    tc_db_default_guard dflt; tc_db_trigger_guard trg;
    tc_db_extra_index_guard xidx; tc_db_view_guard vw;
    tc_db_extra_table_guard xtbl; tc_db_check_guard chk;
    tc_db_generated_guard gen;
    tc_db_conflict_guard cnf;
    tc_db_autoincrement_guard ainc;
    tc_db_strict_guard strct;
    tc_db_deferrable_guard dfrb;
    tc_db_collate_guard cllt;
    tc_db_without_rowid_guard wrow;
    tc_db_partial_index_guard pidx;
    tc_db_desc_index_guard didx;
    tc_db_auto_vacuum_guard avac;
    tc_db_encoding_guard enc;
    tc_db_application_id_guard appid;
    tc_db_page_size_guard pgsz;
    tc_db_default_cache_size_guard dcsz;
    tc_db_schema_format_guard sfmt;
    tc_db_reserved_header_guard rhdr;
    tc_db_reserved_space_guard rspc;
    tc_db_incremental_vacuum_guard ivac;
    tc_db_stat_table_guard stat;
    tc_db_index_collate_guard icoll;
    tc_db_pk_desc_guard pkd;
    tc_db_extra_notnull_guard xnn;
    tc_db_extra_default_guard xdflt;
    tc_db_nonpositive_id_guard npid;
    tc_db_text_storage_guard tstor;
    tc_db_empty_payload_guard epay;
    tc_db_utf8_text_guard utf8;
    tc_db_nul_text_guard nul;
    tc_db_control_text_guard ctl;
    tc_db_created_stamp_guard cstamp;
    tc_db_task_status_guard tstatus;
    tc_db_future_created_guard fcreated;
    tc_db_created_order_guard corder;
    tc_db_created_parent_guard cparent;
    tc_db_null_created_guard ncreated;
    tc_db_null_default_guard ndefault;
    tc_db_null_reference_guard nref;
    tc_db_c1_text_guard c1txt;
    tc_db_bidi_text_guard biditxt;
    tc_db_tag_text_guard tagtxt;
    tc_db_noncharacter_text_guard nonchartxt;
    tc_db_private_use_text_guard puatxt;
    tc_db_zero_width_text_guard zwtxt;
    tc_db_separator_text_guard septxt;
    tc_db_replacement_text_guard reptxt;
    tc_db_invisible_operator_text_guard invtxt;
    tc_db_deprecated_format_text_guard depftxt;
    tc_db_object_replacement_text_guard objtxt;
    tc_db_soft_hyphen_text_guard softtxt;
    tc_db_grapheme_joiner_text_guard graphtxt;
    tc_db_specials_unassigned_text_guard spectxt;
    tc_db_unassigned_format_text_guard fmttxt;
    tc_db_shorthand_format_text_guard shtxt;
    tc_db_musical_format_text_guard mustxt;
    tc_db_egyptian_format_text_guard egytxt;
    tc_db_mongolian_format_text_guard mongtxt;
    tc_db_arabic_format_text_guard arabtxt;
    tc_db_arabic_currency_mark_text_guard arabcurtxt;
    tc_db_arabic_end_of_ayah_text_guard arabayahtxt;
    tc_db_syriac_abbreviation_text_guard syrabbrtxt;
    tc_db_brahmi_number_joiner_text_guard brajoinertxt;
    tc_db_braille_blank_text_guard brablanktxt;
    tc_db_arabic_end_text_guard arabendtxt;
    if(tc_db_index_guard_check(db,&idx)!=TC_DB_INDEX_GUARD_OK
       ||tc_db_pragma_guard_check(db,&prag)!=TC_DB_PRAGMA_GUARD_OK
       ||tc_db_notnull_guard_check(db,&nn)!=TC_DB_NOTNULL_GUARD_OK
       ||tc_db_unique_guard_check(db,&uq)!=TC_DB_UNIQUE_GUARD_OK
       ||tc_db_fk_guard_check(db,&fk)!=TC_DB_FK_GUARD_OK
       ||tc_db_table_guard_check(db,&tbl)!=TC_DB_TABLE_GUARD_OK
       ||tc_db_default_guard_check(db,&dflt)
           !=TC_DB_DEFAULT_GUARD_OK
       ||tc_db_trigger_guard_check(db,&trg)
           !=TC_DB_TRIGGER_GUARD_OK
       ||tc_db_extra_index_guard_check(db,&xidx)
           !=TC_DB_EXTRA_INDEX_GUARD_OK
       ||tc_db_view_guard_check(db,&vw)
           !=TC_DB_VIEW_GUARD_OK
       ||tc_db_extra_table_guard_check(db,&xtbl)
           !=TC_DB_EXTRA_TABLE_GUARD_OK
       ||tc_db_check_guard_check(db,&chk)
           !=TC_DB_CHECK_GUARD_OK
       ||tc_db_generated_guard_check(db,&gen)
           !=TC_DB_GENERATED_GUARD_OK
       ||tc_db_conflict_guard_check(db,&cnf)
           !=TC_DB_CONFLICT_GUARD_OK
       ||tc_db_autoincrement_guard_check(db,&ainc)
           !=TC_DB_AUTOINCREMENT_GUARD_OK
       ||tc_db_strict_guard_check(db,&strct)
           !=TC_DB_STRICT_GUARD_OK
       ||tc_db_deferrable_guard_check(db,&dfrb)
           !=TC_DB_DEFERRABLE_GUARD_OK
       ||tc_db_collate_guard_check(db,&cllt)
           !=TC_DB_COLLATE_GUARD_OK
       ||tc_db_without_rowid_guard_check(db,&wrow)
           !=TC_DB_WITHOUT_ROWID_GUARD_OK
       ||tc_db_partial_index_guard_check(db,&pidx)
           !=TC_DB_PARTIAL_INDEX_GUARD_OK
       ||tc_db_desc_index_guard_check(db,&didx)
           !=TC_DB_DESC_INDEX_GUARD_OK
       ||tc_db_auto_vacuum_guard_check(db,&avac)
           !=TC_DB_AUTO_VACUUM_GUARD_OK
       ||tc_db_encoding_guard_check(db,&enc)
           !=TC_DB_ENCODING_GUARD_OK
       ||tc_db_application_id_guard_check(db,&appid)
           !=TC_DB_APPLICATION_ID_GUARD_OK
       ||tc_db_page_size_guard_check(db,&pgsz)
           !=TC_DB_PAGE_SIZE_GUARD_OK
       ||tc_db_default_cache_size_guard_check(db,&dcsz)
           !=TC_DB_DEFAULT_CACHE_SIZE_GUARD_OK
       ||tc_db_schema_format_guard_check(db,&sfmt)
           !=TC_DB_SCHEMA_FORMAT_GUARD_OK
       ||tc_db_reserved_header_guard_check(db,&rhdr)
           !=TC_DB_RESERVED_HEADER_GUARD_OK
       ||tc_db_reserved_space_guard_check(db,&rspc)
           !=TC_DB_RESERVED_SPACE_GUARD_OK
       ||tc_db_incremental_vacuum_guard_check(db,&ivac)
           !=TC_DB_INCREMENTAL_VACUUM_GUARD_OK
       ||tc_db_stat_table_guard_check(db,&stat)
           !=TC_DB_STAT_TABLE_GUARD_OK
       ||tc_db_index_collate_guard_check(db,&icoll)
           !=TC_DB_INDEX_COLLATE_GUARD_OK
       ||tc_db_pk_desc_guard_check(db,&pkd)
           !=TC_DB_PK_DESC_GUARD_OK
       ||tc_db_extra_notnull_guard_check(db,&xnn)
           !=TC_DB_EXTRA_NOTNULL_GUARD_OK
       ||tc_db_extra_default_guard_check(db,&xdflt)
           !=TC_DB_EXTRA_DEFAULT_GUARD_OK
       ||tc_db_nonpositive_id_guard_check(db,&npid)
           !=TC_DB_NONPOSITIVE_ID_GUARD_OK
       ||tc_db_text_storage_guard_check(db,&tstor)
           !=TC_DB_TEXT_STORAGE_GUARD_OK
       ||tc_db_empty_payload_guard_check(db,&epay)
           !=TC_DB_EMPTY_PAYLOAD_GUARD_OK
       ||tc_db_utf8_text_guard_check(db,&utf8)
           !=TC_DB_UTF8_TEXT_GUARD_OK
       ||tc_db_nul_text_guard_check(db,&nul)
           !=TC_DB_NUL_TEXT_GUARD_OK
       ||tc_db_control_text_guard_check(db,&ctl)
           !=TC_DB_CONTROL_TEXT_GUARD_OK
       ||tc_db_created_stamp_guard_check(db,&cstamp)
           !=TC_DB_CREATED_STAMP_GUARD_OK
       ||tc_db_task_status_guard_check(db,&tstatus)
           !=TC_DB_TASK_STATUS_GUARD_OK
       ||tc_db_future_created_guard_check(db,&fcreated)
           !=TC_DB_FUTURE_CREATED_GUARD_OK
       ||tc_db_created_order_guard_check(db,&corder)
           !=TC_DB_CREATED_ORDER_GUARD_OK
       ||tc_db_created_parent_guard_check(db,&cparent)
           !=TC_DB_CREATED_PARENT_GUARD_OK
       ||tc_db_null_created_guard_check(db,&ncreated)
           !=TC_DB_NULL_CREATED_GUARD_OK
       ||tc_db_null_default_guard_check(db,&ndefault)
           !=TC_DB_NULL_DEFAULT_GUARD_OK
       ||tc_db_null_reference_guard_check(db,&nref)
           !=TC_DB_NULL_REFERENCE_GUARD_OK
       ||tc_db_c1_text_guard_check(db,&c1txt)
           !=TC_DB_C1_TEXT_GUARD_OK
       ||tc_db_bidi_text_guard_check(db,&biditxt)
           !=TC_DB_BIDI_TEXT_GUARD_OK
       ||tc_db_tag_text_guard_check(db,&tagtxt)
           !=TC_DB_TAG_TEXT_GUARD_OK
       ||tc_db_noncharacter_text_guard_check(db,&nonchartxt)
           !=TC_DB_NONCHARACTER_TEXT_GUARD_OK
       ||tc_db_private_use_text_guard_check(db,&puatxt)
           !=TC_DB_PRIVATE_USE_TEXT_GUARD_OK
       ||tc_db_zero_width_text_guard_check(db,&zwtxt)
           !=TC_DB_ZERO_WIDTH_TEXT_GUARD_OK
       ||tc_db_separator_text_guard_check(db,&septxt)
           !=TC_DB_SEPARATOR_TEXT_GUARD_OK
       ||tc_db_replacement_text_guard_check(db,&reptxt)
           !=TC_DB_REPLACEMENT_TEXT_GUARD_OK
       ||tc_db_invisible_operator_text_guard_check(db,&invtxt)
           !=TC_DB_INVISIBLE_OPERATOR_TEXT_GUARD_OK
       ||tc_db_deprecated_format_text_guard_check(db,&depftxt)
           !=TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_OK
       ||tc_db_object_replacement_text_guard_check(db,&objtxt)
           !=TC_DB_OBJECT_REPLACEMENT_TEXT_GUARD_OK
       ||tc_db_soft_hyphen_text_guard_check(db,&softtxt)
           !=TC_DB_SOFT_HYPHEN_TEXT_GUARD_OK
       ||tc_db_grapheme_joiner_text_guard_check(db,&graphtxt)
           !=TC_DB_GRAPHEME_JOINER_TEXT_GUARD_OK
       ||tc_db_specials_unassigned_text_guard_check(db,&spectxt)
           !=TC_DB_SPECIALS_UNASSIGNED_TEXT_GUARD_OK
       ||tc_db_unassigned_format_text_guard_check(db,&fmttxt)
           !=TC_DB_UNASSIGNED_FORMAT_TEXT_GUARD_OK
       ||tc_db_shorthand_format_text_guard_check(db,&shtxt)
           !=TC_DB_SHORTHAND_FORMAT_TEXT_GUARD_OK
       ||tc_db_musical_format_text_guard_check(db,&mustxt)
           !=TC_DB_MUSICAL_FORMAT_TEXT_GUARD_OK
       ||tc_db_egyptian_format_text_guard_check(db,&egytxt)
           !=TC_DB_EGYPTIAN_FORMAT_TEXT_GUARD_OK
       ||tc_db_mongolian_format_text_guard_check(db,&mongtxt)
           !=TC_DB_MONGOLIAN_FORMAT_TEXT_GUARD_OK
       ||tc_db_arabic_format_text_guard_check(db,&arabtxt)
           !=TC_DB_ARABIC_FORMAT_TEXT_GUARD_OK
       ||tc_db_arabic_currency_mark_text_guard_check(db,&arabcurtxt)
           !=TC_DB_ARABIC_CURRENCY_MARK_TEXT_GUARD_OK
       ||tc_db_arabic_end_of_ayah_text_guard_check(db,&arabayahtxt)
           !=TC_DB_ARABIC_END_OF_AYAH_TEXT_GUARD_OK
       ||tc_db_syriac_abbreviation_text_guard_check(db,&syrabbrtxt)
           !=TC_DB_SYRIAC_ABBREVIATION_TEXT_GUARD_OK
       ||tc_db_brahmi_number_joiner_text_guard_check(db,&brajoinertxt)
           !=TC_DB_BRAHMI_NUMBER_JOINER_TEXT_GUARD_OK
       ||tc_db_braille_blank_text_guard_check(db,&brablanktxt)
           !=TC_DB_BRAILLE_BLANK_TEXT_GUARD_OK
       ||tc_db_arabic_end_text_guard_check(db,&arabendtxt)
           !=TC_DB_ARABIC_END_TEXT_GUARD_OK){
      fprintf(stderr,"error: doctor: guard check failed\n");
      return 1;
    }
    long index_problems=tc_db_index_guard_problems(&idx);
    long pragma_problems=tc_db_pragma_guard_problems(&prag);
    long notnull_problems=tc_db_notnull_guard_problems(&nn);
    long unique_problems=tc_db_unique_guard_problems(&uq);
    long fk_problems=tc_db_fk_guard_problems(&fk);
    long table_problems=tc_db_table_guard_problems(&tbl);
    long default_problems=tc_db_default_guard_problems(&dflt);
    long trigger_problems=tc_db_trigger_guard_problems(&trg);
    long extra_index_problems=
        tc_db_extra_index_guard_problems(&xidx);
    long view_problems=tc_db_view_guard_problems(&vw);
    long extra_table_problems=
        tc_db_extra_table_guard_problems(&xtbl);
    long check_problems=tc_db_check_guard_problems(&chk);
    long generated_problems=
        tc_db_generated_guard_problems(&gen);
    long conflict_problems=
        tc_db_conflict_guard_problems(&cnf);
    long autoincrement_problems=
        tc_db_autoincrement_guard_problems(&ainc);
    long strict_problems=
        tc_db_strict_guard_problems(&strct);
    long deferrable_problems=
        tc_db_deferrable_guard_problems(&dfrb);
    long collate_problems=
        tc_db_collate_guard_problems(&cllt);
    long without_rowid_problems=
        tc_db_without_rowid_guard_problems(&wrow);
    long partial_index_problems=
        tc_db_partial_index_guard_problems(&pidx);
    long desc_index_problems=
        tc_db_desc_index_guard_problems(&didx);
    long auto_vacuum_problems=
        tc_db_auto_vacuum_guard_problems(&avac);
    long encoding_problems=
        tc_db_encoding_guard_problems(&enc);
    long application_id_problems=
        tc_db_application_id_guard_problems(&appid);
    long page_size_problems=
        tc_db_page_size_guard_problems(&pgsz);
    long default_cache_size_problems=
        tc_db_default_cache_size_guard_problems(&dcsz);
    long schema_format_problems=
        tc_db_schema_format_guard_problems(&sfmt);
    long reserved_header_problems=
        tc_db_reserved_header_guard_problems(&rhdr);
    long reserved_space_problems=
        tc_db_reserved_space_guard_problems(&rspc);
    long incremental_vacuum_problems=
        tc_db_incremental_vacuum_guard_problems(&ivac);
    long stat_table_problems=
        tc_db_stat_table_guard_problems(&stat);
    long index_collate_problems=
        tc_db_index_collate_guard_problems(&icoll);
    long pk_desc_problems=
        tc_db_pk_desc_guard_problems(&pkd);
    long extra_notnull_problems=
        tc_db_extra_notnull_guard_problems(&xnn);
    long extra_default_problems=
        tc_db_extra_default_guard_problems(&xdflt);
    long nonpositive_id_problems=
        tc_db_nonpositive_id_guard_problems(&npid);
    long text_storage_problems=
        tc_db_text_storage_guard_problems(&tstor);
    long empty_payload_problems=
        tc_db_empty_payload_guard_problems(&epay);
    long utf8_text_problems=
        tc_db_utf8_text_guard_problems(&utf8);
    long nul_text_problems=
        tc_db_nul_text_guard_problems(&nul);
    long control_text_problems=
        tc_db_control_text_guard_problems(&ctl);
    long created_stamp_problems=
        tc_db_created_stamp_guard_problems(&cstamp);
    long task_status_problems=
        tc_db_task_status_guard_problems(&tstatus);
    long future_created_problems=
        tc_db_future_created_guard_problems(&fcreated);
    long created_order_problems=
        tc_db_created_order_guard_problems(&corder);
    long created_parent_problems=
        tc_db_created_parent_guard_problems(&cparent);
    long null_created_problems=
        tc_db_null_created_guard_problems(&ncreated);
    long null_default_problems=
        tc_db_null_default_guard_problems(&ndefault);
    long null_reference_problems=
        tc_db_null_reference_guard_problems(&nref);
    long c1_text_problems=
        tc_db_c1_text_guard_problems(&c1txt);
    long bidi_text_problems=
        tc_db_bidi_text_guard_problems(&biditxt);
    long tag_text_problems=
        tc_db_tag_text_guard_problems(&tagtxt);
    long noncharacter_text_problems=
        tc_db_noncharacter_text_guard_problems(&nonchartxt);
    long private_use_text_problems=
        tc_db_private_use_text_guard_problems(&puatxt);
    long zero_width_text_problems=
        tc_db_zero_width_text_guard_problems(&zwtxt);
    long separator_text_problems=
        tc_db_separator_text_guard_problems(&septxt);
    long replacement_text_problems=
        tc_db_replacement_text_guard_problems(&reptxt);
    long invisible_operator_text_problems=
        tc_db_invisible_operator_text_guard_problems(&invtxt);
    long deprecated_format_text_problems=
        tc_db_deprecated_format_text_guard_problems(&depftxt);
    long object_replacement_text_problems=
        tc_db_object_replacement_text_guard_problems(&objtxt);
    long soft_hyphen_text_problems=
        tc_db_soft_hyphen_text_guard_problems(&softtxt);
    long grapheme_joiner_text_problems=
        tc_db_grapheme_joiner_text_guard_problems(&graphtxt);
    long specials_unassigned_text_problems=
        tc_db_specials_unassigned_text_guard_problems(&spectxt);
    long unassigned_format_text_problems=
        tc_db_unassigned_format_text_guard_problems(&fmttxt);
    long shorthand_format_text_problems=
        tc_db_shorthand_format_text_guard_problems(&shtxt);
    long musical_format_text_problems=
        tc_db_musical_format_text_guard_problems(&mustxt);
    long egyptian_format_text_problems=
        tc_db_egyptian_format_text_guard_problems(&egytxt);
    long mongolian_format_text_problems=
        tc_db_mongolian_format_text_guard_problems(&mongtxt);
    long arabic_format_text_problems=
        tc_db_arabic_format_text_guard_problems(&arabtxt);
    long arabic_currency_mark_text_problems=
        tc_db_arabic_currency_mark_text_guard_problems(&arabcurtxt);
    long arabic_end_of_ayah_text_problems=
        tc_db_arabic_end_of_ayah_text_guard_problems(&arabayahtxt);
    long syriac_abbreviation_text_problems=
        tc_db_syriac_abbreviation_text_guard_problems(&syrabbrtxt);
    long brahmi_number_joiner_text_problems=
        tc_db_brahmi_number_joiner_text_guard_problems(&brajoinertxt);
    long braille_blank_text_problems=
        tc_db_braille_blank_text_guard_problems(&brablanktxt);
    long arabic_end_text_problems=
        tc_db_arabic_end_text_guard_problems(&arabendtxt);
    int healthy=integ.integrity_errors==0&&integ.fk_violations==0
                &&orph.total==0&&index_problems==0
                &&pragma_problems==0&&notnull_problems==0
                &&unique_problems==0&&fk_problems==0
                &&table_problems==0&&default_problems==0
                &&trigger_problems==0
                &&extra_index_problems==0
                &&view_problems==0
                &&extra_table_problems==0
                &&check_problems==0
                &&generated_problems==0
                &&conflict_problems==0
                &&autoincrement_problems==0
                &&strict_problems==0
                &&deferrable_problems==0
                &&collate_problems==0
                &&without_rowid_problems==0
                &&partial_index_problems==0
                &&desc_index_problems==0
                &&auto_vacuum_problems==0
                &&encoding_problems==0
                &&application_id_problems==0
                &&page_size_problems==0
                &&default_cache_size_problems==0
                &&schema_format_problems==0
                &&reserved_header_problems==0
                &&reserved_space_problems==0
                &&incremental_vacuum_problems==0
                &&stat_table_problems==0
                &&index_collate_problems==0
                &&pk_desc_problems==0
                &&extra_notnull_problems==0
                &&extra_default_problems==0
                &&nonpositive_id_problems==0
                &&text_storage_problems==0
                &&empty_payload_problems==0
                &&utf8_text_problems==0
                &&nul_text_problems==0
                &&control_text_problems==0
                &&created_stamp_problems==0
                &&task_status_problems==0
                &&future_created_problems==0
                &&created_order_problems==0
                &&created_parent_problems==0
                &&null_created_problems==0
                &&null_default_problems==0
                &&null_reference_problems==0
                &&c1_text_problems==0
                &&bidi_text_problems==0
                &&tag_text_problems==0
                &&noncharacter_text_problems==0
                &&private_use_text_problems==0
                &&zero_width_text_problems==0
                &&separator_text_problems==0
                &&replacement_text_problems==0
                &&invisible_operator_text_problems==0
                &&deprecated_format_text_problems==0
                &&object_replacement_text_problems==0
                &&soft_hyphen_text_problems==0
                &&grapheme_joiner_text_problems==0
                &&specials_unassigned_text_problems==0
                &&unassigned_format_text_problems==0
                &&shorthand_format_text_problems==0
                &&musical_format_text_problems==0
                &&egyptian_format_text_problems==0
                &&mongolian_format_text_problems==0
                &&arabic_format_text_problems==0
                &&arabic_currency_mark_text_problems==0
                &&arabic_end_of_ayah_text_problems==0
                &&syriac_abbreviation_text_problems==0
                &&brahmi_number_joiner_text_problems==0
                &&braille_blank_text_problems==0
                &&arabic_end_text_problems==0;
    printf("doctor: integrity_errors=%ld fk_violations=%ld "
           "schema_version=%ld user_version=%ld orphans=%ld\n",
           integ.integrity_errors,integ.fk_violations,
           integ.schema_version,integ.user_version,orph.total);
    printf("doctor: orphans messages_missing_room=%ld "
           "messages_missing_agent=%ld dangling_replies=%ld "
           "tasks_missing_room=%ld tasks_missing_agent=%ld "
           "members_missing_room=%ld members_missing_agent=%ld "
           "cross_room_replies=%ld self_replies=%ld "
           "negative_replies=%ld future_replies=%ld\n",
           orph.messages_missing_room,orph.messages_missing_agent,
           orph.dangling_replies,orph.tasks_missing_room,
           orph.tasks_missing_agent,orph.members_missing_room,
           orph.members_missing_agent,orph.cross_room_replies,
           orph.self_replies,orph.negative_replies,
           orph.future_replies);
    printf("doctor: indexes messages_room=%s tasks_room=%s "
           "members_agent=%s index_problems=%ld\n",
           index_word(idx.messages_room),index_word(idx.tasks_room),
           index_word(idx.members_agent),index_problems);
    printf("doctor: pragmas journal_mode=%s busy_timeout_ms=%ld "
           "synchronous=%d foreign_keys=%d pragma_problems=%ld\n",
           prag.journal_mode,prag.busy_timeout_ms,prag.synchronous,
           prag.foreign_keys,pragma_problems);
    printf("doctor: notnull agents_role=%s rooms_topic=%s "
           "tasks_task=%s messages_body=%s notnull_problems=%ld\n",
           notnull_word(nn.agents_role),notnull_word(nn.rooms_topic),
           notnull_word(nn.tasks_task),notnull_word(nn.messages_body),
           notnull_problems);
    printf("doctor: unique agents_name=%s rooms_name=%s "
           "unique_problems=%ld\n",
           unique_word(uq.agents_name),unique_word(uq.rooms_name),
           unique_problems);
    printf("doctor: fk members=%s tasks=%s messages=%s "
           "fk_problems=%ld\n",
           fk_word(fk.members),fk_word(fk.tasks),
           fk_word(fk.messages),fk_problems);
    printf("doctor: tables agents=%s rooms=%s members=%s "
           "tasks=%s messages=%s table_problems=%ld\n",
           table_word(tbl.agents),table_word(tbl.rooms),
           table_word(tbl.members),table_word(tbl.tasks),
           table_word(tbl.messages),table_problems);
    printf("doctor: defaults agents_created=%s rooms_created=%s "
           "tasks_status=%s tasks_created=%s messages_created=%s "
           "messages_reply_to=%s default_problems=%ld\n",
           default_word(dflt.agents_created),
           default_word(dflt.rooms_created),
           default_word(dflt.tasks_status),
           default_word(dflt.tasks_created),
           default_word(dflt.messages_created),
           default_word(dflt.messages_reply_to),default_problems);
    printf("doctor: triggers agents=%s rooms=%s members=%s "
           "tasks=%s messages=%s trigger_problems=%ld\n",
           trigger_word(trg.agents),trigger_word(trg.rooms),
           trigger_word(trg.members),trigger_word(trg.tasks),
           trigger_word(trg.messages),trigger_problems);
    printf("doctor: extra_indexes agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "extra_index_problems=%ld\n",
           extra_index_word(xidx.agents),
           extra_index_word(xidx.rooms),
           extra_index_word(xidx.members),
           extra_index_word(xidx.tasks),
           extra_index_word(xidx.messages),
           extra_index_problems);
    printf("doctor: views count=%ld view_problems=%ld\n",
           vw.views,view_problems);
    printf("doctor: extra_tables count=%ld "
           "extra_table_problems=%ld\n",
           xtbl.tables,extra_table_problems);
    printf("doctor: checks agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "check_problems=%ld\n",
           check_word(chk.agents),check_word(chk.rooms),
           check_word(chk.members),check_word(chk.tasks),
           check_word(chk.messages),check_problems);
    printf("doctor: generated agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "generated_problems=%ld\n",
           generated_word(gen.agents),
           generated_word(gen.rooms),
           generated_word(gen.members),
           generated_word(gen.tasks),
           generated_word(gen.messages),
           generated_problems);
    printf("doctor: conflict agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "conflict_problems=%ld\n",
           conflict_word(cnf.agents),
           conflict_word(cnf.rooms),
           conflict_word(cnf.members),
           conflict_word(cnf.tasks),
           conflict_word(cnf.messages),
           conflict_problems);
    printf("doctor: autoincrement agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "autoincrement_problems=%ld\n",
           autoincrement_word(ainc.agents),
           autoincrement_word(ainc.rooms),
           autoincrement_word(ainc.members),
           autoincrement_word(ainc.tasks),
           autoincrement_word(ainc.messages),
           autoincrement_problems);
    printf("doctor: strict agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "strict_problems=%ld\n",
           strict_word(strct.agents),
           strict_word(strct.rooms),
           strict_word(strct.members),
           strict_word(strct.tasks),
           strict_word(strct.messages),
           strict_problems);
    printf("doctor: deferrable agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "deferrable_problems=%ld\n",
           deferrable_word(dfrb.agents),
           deferrable_word(dfrb.rooms),
           deferrable_word(dfrb.members),
           deferrable_word(dfrb.tasks),
           deferrable_word(dfrb.messages),
           deferrable_problems);
    printf("doctor: collate agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "collate_problems=%ld\n",
           collate_word(cllt.agents),
           collate_word(cllt.rooms),
           collate_word(cllt.members),
           collate_word(cllt.tasks),
           collate_word(cllt.messages),
           collate_problems);
    printf("doctor: without_rowid agents=%s rooms=%s "
           "members=%s tasks=%s messages=%s "
           "without_rowid_problems=%ld\n",
           without_rowid_word(wrow.agents),
           without_rowid_word(wrow.rooms),
           without_rowid_word(wrow.members),
           without_rowid_word(wrow.tasks),
           without_rowid_word(wrow.messages),
           without_rowid_problems);
    printf("doctor: partial_indexes messages_room=%s "
           "tasks_room=%s members_agent=%s "
           "partial_index_problems=%ld\n",
           partial_index_word(pidx.messages_room),
           partial_index_word(pidx.tasks_room),
           partial_index_word(pidx.members_agent),
           partial_index_problems);
    printf("doctor: desc_indexes messages_room=%s "
           "tasks_room=%s members_agent=%s "
           "desc_index_problems=%ld\n",
           desc_index_word(didx.messages_room),
           desc_index_word(didx.tasks_room),
           desc_index_word(didx.members_agent),
           desc_index_problems);
    printf("doctor: auto_vacuum=%s "
           "auto_vacuum_problems=%ld\n",
           auto_vacuum_word(avac.auto_vacuum),
           auto_vacuum_problems);
    printf("doctor: encoding=%s "
           "encoding_problems=%ld\n",
           enc.encoding,encoding_problems);
    printf("doctor: application_id=%ld "
           "application_id_problems=%ld\n",
           appid.application_id,
           application_id_problems);
    printf("doctor: page_size=%ld "
           "page_size_problems=%ld\n",
           pgsz.page_size,
           page_size_problems);
    printf("doctor: default_cache_size=%ld "
           "default_cache_size_problems=%ld\n",
           dcsz.default_cache_size,
           default_cache_size_problems);
    printf("doctor: schema_format=%ld "
           "schema_format_problems=%ld\n",
           sfmt.schema_format,
           schema_format_problems);
    printf("doctor: reserved_header_zero_bytes=%ld "
           "reserved_header_problems=%ld\n",
           rhdr.zero_bytes,
           reserved_header_problems);
    printf("doctor: reserved_space=%ld "
           "reserved_space_problems=%ld\n",
           rspc.reserved_space,
           reserved_space_problems);
    printf("doctor: incremental_vacuum=%ld "
           "incremental_vacuum_problems=%ld\n",
           ivac.incremental_vacuum,
           incremental_vacuum_problems);
    printf("doctor: stat_tables=%ld "
           "stat_table_problems=%ld\n",
           stat.stat_tables,
           stat_table_problems);
    printf("doctor: index_collates "
           "messages_room=%s tasks_room=%s "
           "members_agent=%s "
           "index_collate_problems=%ld\n",
           index_collate_word(icoll.messages_room),
           index_collate_word(icoll.tasks_room),
           index_collate_word(icoll.members_agent),
           index_collate_problems);
    printf("doctor: pk_descs members=%s "
           "pk_desc_problems=%ld\n",
           pk_desc_word(pkd.members),
           pk_desc_problems);
    printf("doctor: extra_notnulls agents=%s "
           "rooms=%s members=%s tasks=%s "
           "messages=%s "
           "extra_notnull_problems=%ld\n",
           extra_notnull_word(xnn.agents),
           extra_notnull_word(xnn.rooms),
           extra_notnull_word(xnn.members),
           extra_notnull_word(xnn.tasks),
           extra_notnull_word(xnn.messages),
           extra_notnull_problems);
    printf("doctor: extra_defaults agents=%s "
           "rooms=%s members=%s tasks=%s "
           "messages=%s "
           "extra_default_problems=%ld\n",
           extra_default_word(xdflt.agents),
           extra_default_word(xdflt.rooms),
           extra_default_word(xdflt.members),
           extra_default_word(xdflt.tasks),
           extra_default_word(xdflt.messages),
           extra_default_problems);
    printf("doctor: nonpositive_ids agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "nonpositive_id_problems=%ld\n",
           nonpositive_id_word(npid.agents),
           nonpositive_id_word(npid.rooms),
           nonpositive_id_word(npid.tasks),
           nonpositive_id_word(npid.messages),
           nonpositive_id_problems);
    printf("doctor: text_storage agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "text_storage_problems=%ld\n",
           text_storage_word(tstor.agents),
           text_storage_word(tstor.rooms),
           text_storage_word(tstor.tasks),
           text_storage_word(tstor.messages),
           text_storage_problems);
    printf("doctor: empty_payloads agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "empty_payload_problems=%ld\n",
           empty_payload_word(epay.agents),
           empty_payload_word(epay.rooms),
           empty_payload_word(epay.tasks),
           empty_payload_word(epay.messages),
           empty_payload_problems);
    printf("doctor: utf8_text agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "utf8_text_problems=%ld\n",
           utf8_text_word(utf8.agents),
           utf8_text_word(utf8.rooms),
           utf8_text_word(utf8.tasks),
           utf8_text_word(utf8.messages),
           utf8_text_problems);
    printf("doctor: nul_text agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "nul_text_problems=%ld\n",
           nul_text_word(nul.agents),
           nul_text_word(nul.rooms),
           nul_text_word(nul.tasks),
           nul_text_word(nul.messages),
           nul_text_problems);
    printf("doctor: control_text agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "control_text_problems=%ld\n",
           control_text_word(ctl.agents),
           control_text_word(ctl.rooms),
           control_text_word(ctl.tasks),
           control_text_word(ctl.messages),
           control_text_problems);
    printf("doctor: created_stamp agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "created_stamp_problems=%ld\n",
           created_stamp_word(cstamp.agents),
           created_stamp_word(cstamp.rooms),
           created_stamp_word(cstamp.tasks),
           created_stamp_word(cstamp.messages),
           created_stamp_problems);
    printf("doctor: task_status tasks=%s "
           "task_status_problems=%ld\n",
           task_status_word(tstatus.tasks),
           task_status_problems);
    printf("doctor: future_created agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "future_created_problems=%ld\n",
           future_created_word(fcreated.agents),
           future_created_word(fcreated.rooms),
           future_created_word(fcreated.tasks),
           future_created_word(fcreated.messages),
           future_created_problems);
    printf("doctor: created_order agents=%s "
           "rooms=%s tasks=%s messages=%s "
           "created_order_problems=%ld\n",
           created_order_word(corder.agents),
           created_order_word(corder.rooms),
           created_order_word(corder.tasks),
           created_order_word(corder.messages),
           created_order_problems);
    printf("doctor: created_parent tasks_room=%s "
           "tasks_agent=%s messages_room=%s "
           "messages_agent=%s "
           "created_parent_problems=%ld\n",
           created_parent_word(cparent.tasks_room),
           created_parent_word(cparent.tasks_agent),
           created_parent_word(cparent.messages_room),
           created_parent_word(cparent.messages_agent),
           created_parent_problems);
    printf("doctor: null_created agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "null_created_problems=%ld\n",
           null_created_word(ncreated.agents),
           null_created_word(ncreated.rooms),
           null_created_word(ncreated.tasks),
           null_created_word(ncreated.messages),
           null_created_problems);
    printf("doctor: null_default tasks_status=%s "
           "null_default_problems=%ld\n",
           null_default_word(ndefault.tasks_status),
           null_default_problems);
    printf("doctor: null_reference members_room=%s "
           "members_agent=%s tasks_room=%s "
           "tasks_agent=%s messages_room=%s "
           "messages_agent=%s "
           "null_reference_problems=%ld\n",
           null_reference_word(nref.members_room),
           null_reference_word(nref.members_agent),
           null_reference_word(nref.tasks_room),
           null_reference_word(nref.tasks_agent),
           null_reference_word(nref.messages_room),
           null_reference_word(nref.messages_agent),
           null_reference_problems);
    printf("doctor: c1_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "c1_text_problems=%ld\n",
           c1_text_word(c1txt.agents),
           c1_text_word(c1txt.rooms),
           c1_text_word(c1txt.tasks),
           c1_text_word(c1txt.messages),
           c1_text_problems);
    printf("doctor: bidi_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "bidi_text_problems=%ld\n",
           bidi_text_word(biditxt.agents),
           bidi_text_word(biditxt.rooms),
           bidi_text_word(biditxt.tasks),
           bidi_text_word(biditxt.messages),
           bidi_text_problems);
    printf("doctor: tag_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "tag_text_problems=%ld\n",
           tag_text_word(tagtxt.agents),
           tag_text_word(tagtxt.rooms),
           tag_text_word(tagtxt.tasks),
           tag_text_word(tagtxt.messages),
           tag_text_problems);
    printf("doctor: noncharacter_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "noncharacter_text_problems=%ld\n",
           noncharacter_text_word(nonchartxt.agents),
           noncharacter_text_word(nonchartxt.rooms),
           noncharacter_text_word(nonchartxt.tasks),
           noncharacter_text_word(nonchartxt.messages),
           noncharacter_text_problems);
    printf("doctor: private_use_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "private_use_text_problems=%ld\n",
           private_use_text_word(puatxt.agents),
           private_use_text_word(puatxt.rooms),
           private_use_text_word(puatxt.tasks),
           private_use_text_word(puatxt.messages),
           private_use_text_problems);
    printf("doctor: zero_width_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "zero_width_text_problems=%ld\n",
           zero_width_text_word(zwtxt.agents),
           zero_width_text_word(zwtxt.rooms),
           zero_width_text_word(zwtxt.tasks),
           zero_width_text_word(zwtxt.messages),
           zero_width_text_problems);
    printf("doctor: separator_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "separator_text_problems=%ld\n",
           separator_text_word(septxt.agents),
           separator_text_word(septxt.rooms),
           separator_text_word(septxt.tasks),
           separator_text_word(septxt.messages),
           separator_text_problems);
    printf("doctor: replacement_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "replacement_text_problems=%ld\n",
           replacement_text_word(reptxt.agents),
           replacement_text_word(reptxt.rooms),
           replacement_text_word(reptxt.tasks),
           replacement_text_word(reptxt.messages),
           replacement_text_problems);
    printf("doctor: invisible_operator_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "invisible_operator_text_problems=%ld\n",
           invisible_operator_text_word(invtxt.agents),
           invisible_operator_text_word(invtxt.rooms),
           invisible_operator_text_word(invtxt.tasks),
           invisible_operator_text_word(invtxt.messages),
           invisible_operator_text_problems);
    printf("doctor: deprecated_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "deprecated_format_text_problems=%ld\n",
           deprecated_format_text_word(depftxt.agents),
           deprecated_format_text_word(depftxt.rooms),
           deprecated_format_text_word(depftxt.tasks),
           deprecated_format_text_word(depftxt.messages),
           deprecated_format_text_problems);
    printf("doctor: object_replacement_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "object_replacement_text_problems=%ld\n",
           object_replacement_text_word(objtxt.agents),
           object_replacement_text_word(objtxt.rooms),
           object_replacement_text_word(objtxt.tasks),
           object_replacement_text_word(objtxt.messages),
           object_replacement_text_problems);
    printf("doctor: soft_hyphen_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "soft_hyphen_text_problems=%ld\n",
           soft_hyphen_text_word(softtxt.agents),
           soft_hyphen_text_word(softtxt.rooms),
           soft_hyphen_text_word(softtxt.tasks),
           soft_hyphen_text_word(softtxt.messages),
           soft_hyphen_text_problems);
    printf("doctor: grapheme_joiner_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "grapheme_joiner_text_problems=%ld\n",
           grapheme_joiner_text_word(graphtxt.agents),
           grapheme_joiner_text_word(graphtxt.rooms),
           grapheme_joiner_text_word(graphtxt.tasks),
           grapheme_joiner_text_word(graphtxt.messages),
           grapheme_joiner_text_problems);
    printf("doctor: specials_unassigned_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "specials_unassigned_text_problems=%ld\n",
           specials_unassigned_text_word(spectxt.agents),
           specials_unassigned_text_word(spectxt.rooms),
           specials_unassigned_text_word(spectxt.tasks),
           specials_unassigned_text_word(spectxt.messages),
           specials_unassigned_text_problems);
    printf("doctor: unassigned_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "unassigned_format_text_problems=%ld\n",
           unassigned_format_text_word(fmttxt.agents),
           unassigned_format_text_word(fmttxt.rooms),
           unassigned_format_text_word(fmttxt.tasks),
           unassigned_format_text_word(fmttxt.messages),
           unassigned_format_text_problems);
    printf("doctor: shorthand_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "shorthand_format_text_problems=%ld\n",
           shorthand_format_text_word(shtxt.agents),
           shorthand_format_text_word(shtxt.rooms),
           shorthand_format_text_word(shtxt.tasks),
           shorthand_format_text_word(shtxt.messages),
           shorthand_format_text_problems);
    printf("doctor: musical_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "musical_format_text_problems=%ld\n",
           musical_format_text_word(mustxt.agents),
           musical_format_text_word(mustxt.rooms),
           musical_format_text_word(mustxt.tasks),
           musical_format_text_word(mustxt.messages),
           musical_format_text_problems);
    printf("doctor: egyptian_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "egyptian_format_text_problems=%ld\n",
           egyptian_format_text_word(egytxt.agents),
           egyptian_format_text_word(egytxt.rooms),
           egyptian_format_text_word(egytxt.tasks),
           egyptian_format_text_word(egytxt.messages),
           egyptian_format_text_problems);
    printf("doctor: mongolian_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "mongolian_format_text_problems=%ld\n",
           mongolian_format_text_word(mongtxt.agents),
           mongolian_format_text_word(mongtxt.rooms),
           mongolian_format_text_word(mongtxt.tasks),
           mongolian_format_text_word(mongtxt.messages),
           mongolian_format_text_problems);
    printf("doctor: arabic_format_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "arabic_format_text_problems=%ld\n",
           arabic_format_text_word(arabtxt.agents),
           arabic_format_text_word(arabtxt.rooms),
           arabic_format_text_word(arabtxt.tasks),
           arabic_format_text_word(arabtxt.messages),
           arabic_format_text_problems);
    printf("doctor: arabic_currency_mark_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "arabic_currency_mark_text_problems=%ld\n",
           arabic_currency_mark_text_word(arabcurtxt.agents),
           arabic_currency_mark_text_word(arabcurtxt.rooms),
           arabic_currency_mark_text_word(arabcurtxt.tasks),
           arabic_currency_mark_text_word(arabcurtxt.messages),
           arabic_currency_mark_text_problems);
    printf("doctor: arabic_end_of_ayah_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "arabic_end_of_ayah_text_problems=%ld\n",
           arabic_end_of_ayah_text_word(arabayahtxt.agents),
           arabic_end_of_ayah_text_word(arabayahtxt.rooms),
           arabic_end_of_ayah_text_word(arabayahtxt.tasks),
           arabic_end_of_ayah_text_word(arabayahtxt.messages),
           arabic_end_of_ayah_text_problems);
    printf("doctor: syriac_abbreviation_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "syriac_abbreviation_text_problems=%ld\n",
           syriac_abbreviation_text_word(syrabbrtxt.agents),
           syriac_abbreviation_text_word(syrabbrtxt.rooms),
           syriac_abbreviation_text_word(syrabbrtxt.tasks),
           syriac_abbreviation_text_word(syrabbrtxt.messages),
           syriac_abbreviation_text_problems);
    printf("doctor: brahmi_number_joiner_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "brahmi_number_joiner_text_problems=%ld\n",
           brahmi_number_joiner_text_word(brajoinertxt.agents),
           brahmi_number_joiner_text_word(brajoinertxt.rooms),
           brahmi_number_joiner_text_word(brajoinertxt.tasks),
           brahmi_number_joiner_text_word(brajoinertxt.messages),
           brahmi_number_joiner_text_problems);
    printf("doctor: braille_blank_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "braille_blank_text_problems=%ld\n",
           braille_blank_text_word(brablanktxt.agents),
           braille_blank_text_word(brablanktxt.rooms),
           braille_blank_text_word(brablanktxt.tasks),
           braille_blank_text_word(brablanktxt.messages),
           braille_blank_text_problems);
    printf("doctor: arabic_end_text agents=%s "
           "rooms=%s tasks=%s "
           "messages=%s "
           "arabic_end_text_problems=%ld\n",
           arabic_end_text_word(arabendtxt.agents),
           arabic_end_text_word(arabendtxt.rooms),
           arabic_end_text_word(arabendtxt.tasks),
           arabic_end_text_word(arabendtxt.messages),
           arabic_end_text_problems);
    printf("doctor: %s\n",healthy?"healthy":"unhealthy");
    if(!healthy){ sqlite3_close(db); return 1; }
  }
  else if(!strcmp(cmd,"task-status")&&argc>=4){
    /* arch-10: CLI wiring of tc_task_set_status (0.20.0, arch-01
       #889), api-02/arch-06 facade pattern. The library keeps
       status free-form caller vocabulary; the CLI is the edge
       with a constrained vocabulary, so a typo ("workign")
       cannot silently mint a new status bucket the PAGE task
       parser ([a-z]+ status) would then misread. The id comes
       from `tasks <room>` / /api/tasks [task#id]. An owner order
       is refused: its status is a kind marker, not a state. */
    static const char *const vocab[]={"assigned","working","blocked","done"};
    long tid=0;
    if(!tc_api_parse_id(argv[2],&tid)){
      fprintf(stderr,"error: invalid task id %s\n",argv[2]); return 1;
    }
    int known=0;
    for(size_t i=0;i<sizeof vocab/sizeof *vocab;i++)
      if(!strcmp(argv[3],vocab[i])) known=1;
    if(!known){
      fprintf(stderr,"error: invalid status %s (assigned|working|blocked|done)\n",argv[3]);
      return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    char current[64]="";
    tc_error e=tc_task_get(h,tid,task_status_cb,current);
    if(e==TC_ERR_NOT_FOUND){
      fprintf(stderr,"error: no task #%ld\n",tid); tc_close(h); return 1;
    }
    if(e!=TC_OK){
      fprintf(stderr,"error: task: %s\n",tc_strerror(e)); tc_close(h); return 1;
    }
    if(!strcmp(current,"order")){
      fprintf(stderr,"error: task #%ld is an owner order, not an engineer task\n",tid);
      tc_close(h); return 1;
    }
    e=tc_task_set_status(h,tid,argv[3]);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: status: %s\n",tc_strerror(e)); return 1; }
    printf("task #%ld: %s\n",tid,argv[3]);
  }
  else if(!strcmp(cmd,"search")&&argc>=4){
    /* arch-06: CLI wiring of tc_messages_search (arch-08), which
       was facade-only: proven by header_test.c but unreachable
       from the shipped CLI, so finding one past verdict/order in
       a long room meant dumping `read` and grepping by hand.
       Same tc_open pattern as agent-counts/room-cursor. The
       needle is every remaining argument joined, and stays
       literal text through the facade ('%', '_' and '\\' match
       only themselves; ASCII case-insensitive). Unknown room
       fails like every other CLI command even though the facade
       answers zero rows for an unknown id; no matches is empty
       output with exit 0. Limit is the facade default (200):
       a needle matching more than that is a listing, not a
       search, and belongs to `read`. */
    char *needle=join_args(argc,argv,3);
    if(!*needle){
      fprintf(stderr,"usage: teamchat search <room> <needle...>\n");
      free(needle); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); free(needle); return 1; }
    long rid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]);
      tc_close(h); free(needle); return 1;
    }
    tc_error e=tc_messages_search(h,rid,needle,0,search_cb,NULL,NULL);
    tc_close(h); free(needle);
    if(e!=TC_OK){ fprintf(stderr,"error: search: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"member-check")&&argc>=4){
    /* arch-10: CLI wiring of tc_member_check (0.21.0, arch-08
       #979), which was facade-only: proven by header_test.c but
       unreachable from the shipped CLI, so asking whether an
       agent is assigned to a room still needed raw SQL or a
       doomed post attempt. Same tc_open pattern as
       agent-counts/room-counts: the facade answers 0 for an
       absent room/agent id, but the CLI names both, so an
       unknown name fails like every other CLI command. Exit
       status is the verdict (0 member, 1 not member) so scripts
       can gate on it without parsing, like doctor. Read-only:
       checking never joins, so a non-member's later post is
       still refused. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long rid=0,aid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]); tc_close(h); return 1;
    }
    if(tc_agent_id_of(h,argv[3],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[3]); tc_close(h); return 1;
    }
    int member=0;
    tc_error e=tc_member_check(h,rid,aid,&member);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: member-check: %s\n",tc_strerror(e)); return 1; }
    printf("%s in %s: %s\n",argv[3],argv[2],member?"member":"not member");
    if(!member){ sqlite3_close(db); return 1; }
  }
  else if(!strcmp(cmd,"member-remove")&&argc>=4){
    /* arch-01: CLI wiring of tc_member_remove (0.22.0, arch-09
       #1007), which was facade-only: proven by header_test.c but
       unreachable from the shipped CLI, so rotating an agent out
       of a room still needed raw SQL -- the half-shipped state
       arch-10 #1005 named for member-check. Same tc_open pattern
       as member-check: the facade is idempotent for absent ids,
       but the CLI names both room and agent, so an unknown name
       fails like every other CLI command and removes nothing.
       tc_member_check runs first only so the line can truthfully
       distinguish "removed" from "already not member"; both exit
       0, because goal-state idempotence is the facade contract
       and the CLI must not invent a failure the library defines
       as success. Only the members row is deleted: messages,
       tasks and sibling-room membership are untouched, a later
       post is refused as for any non-member, and assign re-joins. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long rid=0,aid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]); tc_close(h); return 1;
    }
    if(tc_agent_id_of(h,argv[3],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[3]); tc_close(h); return 1;
    }
    int member=0;
    tc_error e=tc_member_check(h,rid,aid,&member);
    if(e==TC_OK) e=tc_member_remove(h,rid,aid);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: member-remove: %s\n",tc_strerror(e)); return 1; }
    if(member) printf("%s removed from %s\n",argv[3],argv[2]);
    else printf("%s not in %s: already not member\n",argv[3],argv[2]);
  }
  else if(!strcmp(cmd,"replies")&&argc>=3){
    /* api-01: CLI wiring of tc_replies_to_message (arch-09),
       which was facade-only: proven by header_test.c but
       unreachable from the shipped CLI, so "who answered this
       order/verdict" meant dumping `read` and grepping reply_to
       by hand (arch-06 #983 gap). Same tc_open pattern as
       search. Direct replies only -- a reply to a reply belongs
       to that reply's listing, depth stays the caller's call.
       The facade answers zero rows for an absent message id,
       but the CLI names one message, so existence is checked
       first (tc_message_get): an unknown id fails like
       task-status instead of masquerading as "no replies",
       while a real message with no replies is empty output
       with exit 0. Id parse is arch-10's strict shape: a
       leading digit and nothing after the number, so "12junk"
       and "-3" are refused, never silently read as 12. Limit
       is the facade default (200), as in search. */
    long mid=0;
    if(!tc_api_parse_id(argv[2],&mid)){
      fprintf(stderr,"error: invalid message id %s\n",argv[2]); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    tc_error e=tc_message_get(h,mid,exists_cb,NULL);
    if(e==TC_ERR_NOT_FOUND){
      fprintf(stderr,"error: no message #%ld\n",mid);
      tc_close(h); return 1;
    }
    if(e!=TC_OK){
      fprintf(stderr,"error: message: %s\n",tc_strerror(e));
      tc_close(h); return 1;
    }
    e=tc_replies_to_message(h,mid,0,search_cb,NULL,NULL);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: replies: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"agent-rooms")&&argc>=3){
    /* api-02: CLI wiring of tc_rooms_for_agent (arch-09), which
       was facade-only: agent-counts says how many rooms an agent
       is in, but which ones still needed raw SQL or a rooms walk
       with member-check per room. Same tc_open pattern as
       agent-counts: the facade answers zero rows for an unknown
       agent id, but the CLI names an agent, so an unknown name
       fails like every other CLI command; a known agent in no
       rooms is empty output with exit 0. Rooms the agent is not
       a member of never appear (facade contract). Lines go
       through src/api/format tc_api_room_line, so this listing
       is byte-shaped like `rooms` / /api/rooms. Limit is the
       facade default (200), as in search/replies. */
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long aid=0;
    if(tc_agent_id_of(h,argv[2],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_error e=tc_rooms_for_agent(h,aid,0,agent_room_cb,NULL,NULL);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: agent-rooms: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"totals")){
    /* db-03: CLI wiring of tc_count_totals (arch-05), which was
       facade-only: room-counts/agent-counts answer per room/agent,
       but an operator checking the whole database (before backup,
       deploy, or a rotation verdict) still needed raw SQL or
       summing listings past their caps. Same tc_open pattern as
       agent-counts/room-counts. Read-only census: counting
       creates nothing. Extra arguments are refused rather than
       ignored, so "totals lab" can never silently print global
       numbers where room numbers were expected -- room-counts
       is the per-room command. */
    if(argc!=2){
      fprintf(stderr,"usage: teamchat totals\n"); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    tc_totals t;
    tc_error e=tc_count_totals(h,&t);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: totals: %s\n",tc_strerror(e)); return 1; }
    printf("totals: %ld rooms, %ld agents, %ld messages, %ld tasks\n",
           t.rooms,t.agents,t.messages,t.tasks);
  }
  else if(!strcmp(cmd,"room-members")){
    /* api-03: CLI wiring of tc_members_in_room (arch-04), which
       was facade-only: room-counts says how many members a room
       has and member-check answers for one named agent, but who
       is assigned to an isolated room still needed raw SQL or a
       member-check per known agent. Same tc_open pattern as
       agent-rooms: the facade answers zero rows for an unknown
       room id, but the CLI names a room, so an unknown name
       fails like every other CLI command; an existing room with
       no members is empty output with exit 0. Non-members never
       appear (facade contract). Lines go through src/api/format
       tc_api_agent_line, so this listing is byte-shaped like
       `agents` / /api/agents. Argument parsing is strict:
       exactly one room name, so a stray extra argument is a
       usage error instead of being silently ignored while the
       operator believes it narrowed the listing. Limit is the
       facade default (200), as in search/replies/agent-rooms. */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat room-members <room>\n");
      return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long rid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_error e=tc_members_in_room(h,rid,0,room_member_cb,NULL,NULL);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: room-members: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"agent-tasks")){
    /* arch-02: CLI wiring of tc_tasks_for_agent, which was
       facade-only: proven by header_test.c but unreachable from
       the shipped CLI, so "what does this agent carry" still
       needed a room-by-room `tasks` walk or raw SQL -- the
       load/next-work question the never-stop loop asks every
       rotation. Same tc_open pattern as agent-rooms: the
       facade answers zero rows for an unknown agent id, but
       the CLI names an agent, so an unknown name fails like
       every other CLI command; a known agent with no tasks is
       empty output with exit 0. Other agents' tasks never
       appear, order is ascending task id across rooms (facade
       contract). Argument parsing is strict, api-03
       room-members shape: exactly one agent name, so a stray
       extra argument is a usage error instead of being
       silently ignored. Limit is the facade default (200), as
       in search/replies/agent-rooms. */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat agent-tasks <agent>\n");
      return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long aid=0;
    if(tc_agent_id_of(h,argv[2],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_error e=tc_tasks_for_agent(h,aid,0,agent_task_cb,NULL,NULL);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: agent-tasks: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"agent-messages")){
    /* arch-03: CLI wiring of tc_messages_for_agent, which was
       facade-only: proven by header_test.c but unreachable from
       the shipped CLI, so "what has this agent said" still
       needed a room-by-room `read` walk or raw SQL -- the
       history question the never-stop loop asks when rotating
       an engineer back in. Completes the agent-centric CLI trio
       with agent-rooms/agent-tasks. Same tc_open pattern as
       agent-tasks: unknown name fails like every other CLI
       command, known agent with no messages is empty output
       exit 0, other agents never appear, ascending message id
       across rooms (facade contract), strict one-argument
       parsing, facade default limit (200). */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat agent-messages <agent>\n");
      return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long aid=0;
    if(tc_agent_id_of(h,argv[2],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_error e=tc_messages_for_agent(h,aid,0,agent_message_cb,NULL,NULL);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: agent-messages: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"message")){
    /* api-01: CLI wiring of tc_message_get (arch-03), which was
       facade-only as a read: replies uses it only as an existence
       probe, so fetching one known verdict/order by id still
       meant dumping `read` for its room and grepping -- and the
       caller had to know the room, which the getter does not
       need. Same tc_open pattern as replies: the facade answers
       TC_ERR_NOT_FOUND for an absent id, so an unknown id fails
       like task-status instead of printing nothing. The line
       goes through src/api/format tc_api_message_line, prefixed
       with the room id because the caller did not name a room.
       Id parse is replies' strict shape: a leading digit and
       nothing after the number, so "12junk" and "-3" are
       refused, never silently read as 12. Argument parsing is
       strict, api-03 room-members shape: exactly one message
       id, so a stray extra argument is a usage error instead
       of being silently ignored. Read-only: fetching a message
       changes nothing. */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat message <message-id>\n");
      return 1;
    }
    long mid=0;
    if(!tc_api_parse_id(argv[2],&mid)){
      fprintf(stderr,"error: invalid message id %s\n",argv[2]); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    tc_error e=tc_message_get(h,mid,message_show_cb,NULL);
    tc_close(h);
    if(e==TC_ERR_NOT_FOUND){
      fprintf(stderr,"error: no message #%ld\n",mid); return 1;
    }
    if(e!=TC_OK){ fprintf(stderr,"error: message: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"room-activity")){
    /* arch-04: CLI wiring of tc_rooms_by_activity, which was
       facade-only: rooms lists by id and room-cursor answers
       for one named room, but "which room moved last" -- the
       never-stop loop's rotation question -- needed a cursor
       call per room or raw SQL. Same tc_open pattern as
       totals: most-recently-active first by newest message
       id, empty rooms last (facade contract). Argument
       parsing is strict, totals shape: no argument, so a
       stray room name is a usage error instead of being
       silently ignored while the operator believes it
       narrowed the listing. Limit is the facade default
       (200). Read-only: listing activity changes nothing. */
    if(argc!=2){
      fprintf(stderr,"usage: teamchat room-activity\n");
      return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    tc_error e=tc_rooms_by_activity(h,0,room_activity_cb,NULL,NULL);
    tc_close(h);
    if(e!=TC_OK){ fprintf(stderr,"error: room-activity: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"task")){
    /* api-02: CLI wiring of tc_task_get (arch-01) as a read,
       which was facade-only in that role: task-status uses it
       only as an owner-order probe, so fetching one known
       assignment/order by id still meant dumping `tasks` for
       its room and grepping -- and the caller had to know the
       room, which the getter does not need. Mirror of api-01
       `message`: same tc_open pattern, line through
       src/api/format tc_api_task_line prefixed with the room
       id, absent id fails like task-status instead of printing
       nothing, strict id parse (leading digit, nothing after
       the number) and strict one-argument parsing. Read-only:
       an owner order (status "order") prints truthfully --
       refusing to move it is task-status's job, not hiding it. */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat task <task-id>\n"); return 1;
    }
    long tid=0;
    if(!tc_api_parse_id(argv[2],&tid)){
      fprintf(stderr,"error: invalid task id %s\n",argv[2]); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    tc_error e=tc_task_get(h,tid,task_show_cb,NULL);
    tc_close(h);
    if(e==TC_ERR_NOT_FOUND){
      fprintf(stderr,"error: no task #%ld\n",tid); return 1;
    }
    if(e!=TC_OK){ fprintf(stderr,"error: task: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"room-show")){
    /* api-03: CLI wiring of tc_room_get (arch-06), which was
       facade-only: `rooms` lists every room and room-counts /
       room-cursor answer numbers for one room, but fetching one
       named room's own line (topic + message count) still meant
       dumping the full listing and grepping. Mirror of api-01
       `message` / api-02 `task` for the room getter, with the
       name resolved first (tc_room_id_of) because the CLI names
       a room, not an id: an unknown name fails like every other
       CLI command instead of printing nothing, while an existing
       empty room prints its line with 0 messages. The line goes
       through src/api/format tc_api_room_line via the same
       printer agent-rooms uses, byte-shaped like `rooms` /
       /api/rooms. Argument parsing is strict, room-members
       shape: exactly one room name. Read-only: fetching a room
       creates/changes nothing. */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat room-show <room>\n"); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long rid=0;
    if(tc_room_id_of(h,argv[2],&rid)!=TC_OK){
      fprintf(stderr,"error: no room %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_error e=tc_room_get(h,rid,agent_room_cb,NULL);
    tc_close(h);
    if(e==TC_ERR_NOT_FOUND){
      fprintf(stderr,"error: no room %s\n",argv[2]); return 1;
    }
    if(e!=TC_OK){ fprintf(stderr,"error: room-show: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"agent-show")){
    /* api-04: CLI wiring of tc_agent_get (arch-06), the last
       facade-only by-id getter: message (api-01), task (api-02)
       and room-show (api-03) wired theirs, but fetching one
       named agent's own line (name + role) still meant dumping
       the full `agents` listing and grepping. Mirror of api-03
       room-show for the agent getter, with the name resolved
       first (tc_agent_id_of) because the CLI names an agent,
       not an id: an unknown name fails like every other CLI
       command instead of printing nothing. The line goes
       through src/api/format tc_api_agent_line, byte-shaped
       like `agents` / /api/agents. Argument parsing is strict,
       room-show shape: exactly one agent name. Read-only:
       fetching an agent creates/changes nothing. */
    if(argc!=3){
      fprintf(stderr,"usage: teamchat agent-show <agent>\n"); return 1;
    }
    tc_handle *h=NULL;
    if(tc_open(path,&h)!=TC_OK){ fprintf(stderr,"error: open\n"); return 1; }
    long aid=0;
    if(tc_agent_id_of(h,argv[2],&aid)!=TC_OK){
      fprintf(stderr,"error: no agent %s\n",argv[2]); tc_close(h); return 1;
    }
    tc_error e=tc_agent_get(h,aid,agent_show_cb,NULL);
    tc_close(h);
    if(e==TC_ERR_NOT_FOUND){
      fprintf(stderr,"error: no agent %s\n",argv[2]); return 1;
    }
    if(e!=TC_OK){ fprintf(stderr,"error: agent-show: %s\n",tc_strerror(e)); return 1; }
  }
  else if(!strcmp(cmd,"backup")&&argc>=3){
    /* db-02: CLI wiring of the db backup module, which was
       module-tested only: an operator about to deploy or migrate
       still copied a live WAL database by hand, which can tear
       while writers are active. tc_backup_snapshot goes through
       the sqlite3_backup API on the already-open handle,
       refuses an existing destination untouched, and publishes
       atomically; the snapshot is then integrity-verified
       read-only, and success is claimed only after verify
       passes. A snapshot that fails verify is left in place for
       inspection but reported as failure, never as a backup. */
    int rc=tc_backup_snapshot(db,argv[2]);
    if(rc==TC_BACKUP_EEXIST){
      fprintf(stderr,"error: backup destination exists: %s\n",argv[2]);
      return 1;
    }
    if(rc!=TC_BACKUP_OK){
      fprintf(stderr,"error: backup failed: %s\n",argv[2]); return 1;
    }
    if(tc_backup_verify(argv[2])!=TC_BACKUP_OK){
      fprintf(stderr,"error: backup written but integrity verify "
                     "failed: %s\n",argv[2]);
      return 1;
    }
    printf("backup: %s (integrity ok)\n",argv[2]);
  }
  else { fprintf(stderr,"usage: teamchat init|agent|room|assign|post|read|agents|rooms|tasks|evolve|agent-counts|room-cursor|room-counts|doctor|task-status|search|member-check|member-remove|replies|agent-rooms|room-members|backup|totals|agent-tasks|agent-messages|message|room-activity|task|room-show|agent-show|version ...\n"); return 1; }
  sqlite3_close(db); return 0;
}
