/* api module: plain-text API line format, single truth.
   Step A of owner #60 library refactor (arch-10): format only —
   no SQL, no socket, no domain writes. teamserver owns transport
   and queries; this module owns the exact bytes clients parse:
     message: #<id> [>reply] <agent>: <body>
     room:    <name>: <topic> (<count> messages)
     agent:   <name> (<role>)
     task:    <agent> [<status>] [task#<id>] <task>
   The task id is the tasks-table row id (an order is a task row
   with status "order"), NOT a message id: clients must not jump
   to message #<id> with it. It sits after the status bracket so
   existing parsers still read agent and status unchanged and
   only see the id field prefixed to the task text; free text
   stays last, so a task body starting with "[task#9]" is still
   unambiguous. Every line ends with one '\n'. Golden fixtures
   freeze these bytes; changing a format here must change golden
   deliberately.
   Returned strings are malloc'd, caller frees. NULL text = "". */
#ifndef TEAMCHAT_API_FORMAT_H
#define TEAMCHAT_API_FORMAT_H
char *tc_api_message_line(long long id, long long reply_to,
                          const char *agent, const char *body);
char *tc_api_room_line(const char *name, const char *topic,
                       long long message_count);
char *tc_api_agent_line(const char *name, const char *role);
char *tc_api_task_line(long long id, const char *agent,
                       const char *status, const char *task);
#endif
