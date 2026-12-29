/* security-02: reply_to cross-room integrity (src/security/
   reply_integrity.h), wired into core tc_post so CLI, HTTP and
   the public API all share it. A parent in another room, a
   nonexistent parent, or a negative id must be neutralised to
   0 with the message body preserved; a same-room parent and
   reply_to 0 pass through unchanged. */
#include <stdio.h>
#include <stdlib.h>

#include "../src/core/core.h"
#include "../src/security/reply_integrity.h"

static int fails = 0;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } \
  } while (0)

static long stored_reply_to(sqlite3 *db, long mid) {
  sqlite3_stmt *st;
  long rt = -99;
  if (sqlite3_prepare_v2(db,
          "SELECT COALESCE(reply_to,0) FROM messages WHERE id=?",
          -1, &st, NULL) != SQLITE_OK)
    return rt;
  sqlite3_bind_int64(st, 1, mid);
  if (sqlite3_step(st) == SQLITE_ROW) rt = (long)sqlite3_column_int64(st, 0);
  sqlite3_finalize(st);
  return rt;
}

int main(void) {
  const char *path = "/tmp/security_reply_integrity_test.db";
  sqlite3 *db = NULL;
  remove(path);
  CHECK(sqlite3_open(path, &db) == SQLITE_OK);
  CHECK(sqlite3_exec(db,
      "CREATE TABLE rooms(id INTEGER PRIMARY KEY,name TEXT,topic TEXT);"
      "CREATE TABLE agents(id INTEGER PRIMARY KEY,name TEXT,role TEXT);"
      "CREATE TABLE members(room_id INTEGER,agent_id INTEGER);"
      "CREATE TABLE messages(id INTEGER PRIMARY KEY,room_id INTEGER,"
      "agent_id INTEGER,body TEXT,reply_to INTEGER DEFAULT 0);",
      NULL, NULL, NULL) == SQLITE_OK);

  long room_a = tc_ensure_room(db, "room-a", "a");
  long room_b = tc_ensure_room(db, "room-b", "b");
  long agent = tc_ensure_agent(db, "poster", "guest");
  CHECK(room_a > 0 && room_b > 0 && agent > 0);

  long in_a = tc_post(db, room_a, agent, "parent in a", 0);
  long in_b = tc_post(db, room_b, agent, "parent in b", 0);
  CHECK(in_a > 0 && in_b > 0);

  /* Pure check: same room ok, cross-room/nonexistent/negative no. */
  CHECK(tc_security_reply_valid(db, room_a, 0) == 1);
  CHECK(tc_security_reply_valid(db, room_a, in_a) == 1);
  CHECK(tc_security_reply_valid(db, room_a, in_b) == 0);
  CHECK(tc_security_reply_valid(db, room_b, in_a) == 0);
  CHECK(tc_security_reply_valid(db, room_a, 999999) == 0);
  CHECK(tc_security_reply_valid(db, room_a, -1) == 0);
  CHECK(tc_security_reply_valid(db, 0, in_a) == 0);
  CHECK(tc_security_reply_valid(NULL, room_a, in_a) == 0);
  CHECK(tc_security_reply_sanitise(db, room_a, in_a) == in_a);
  CHECK(tc_security_reply_sanitise(db, room_a, in_b) == 0);
  CHECK(tc_security_reply_sanitise(db, room_a, 0) == 0);

  /* Wired path: tc_post neutralises, body still lands. */
  long same = tc_post(db, room_a, agent, "same-room reply", in_a);
  CHECK(same > 0 && stored_reply_to(db, same) == in_a);
  long cross = tc_post(db, room_a, agent, "cross-room attempt", in_b);
  CHECK(cross > 0 && stored_reply_to(db, cross) == 0);
  long dangling = tc_post(db, room_b, agent, "dangling attempt", 999999);
  CHECK(dangling > 0 && stored_reply_to(db, dangling) == 0);
  long negative = tc_post(db, room_b, agent, "negative attempt", -5);
  CHECK(negative > 0 && stored_reply_to(db, negative) == 0);
  long plain = tc_post(db, room_b, agent, "plain post", 0);
  CHECK(plain > 0 && stored_reply_to(db, plain) == 0);

  /* Strict parse (security-02): digits only, overflow-safe.
     atol turned "123junk" into parent 123; that must now
     neutralise to 0 while a clean id (leading zeros ok) and
     the empty/absent field pass. */
  long parsed = -1;
  CHECK(tc_security_reply_parse("123", &parsed) == 1 && parsed == 123);
  CHECK(tc_security_reply_parse("000123", &parsed) == 1 && parsed == 123);
  CHECK(tc_security_reply_parse("0", &parsed) == 1 && parsed == 0);
  CHECK(tc_security_reply_parse("", &parsed) == 1 && parsed == 0);
  parsed = 7;
  CHECK(tc_security_reply_parse("123junk", &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse("junk123", &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse("-5", &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse("+5", &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse(" 5", &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse("5 ", &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse("99999999999999999999999999",
                                &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse(NULL, &parsed) == 0 && parsed == 0);
  CHECK(tc_security_reply_parse("123", NULL) == 0);

  sqlite3_close(db);
  remove(path);
  if (fails) { printf("security-reply-integrity FAIL %d\n", fails); return 1; }
  printf("security-reply-integrity-ok\n");
  return 0;
}
