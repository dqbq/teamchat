/* api-02: exact plain-text API line bytes (golden contract). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/api/format.h"

static void expect(char *got, const char *want){
  assert(got && strcmp(got, want) == 0);
  free(got);
}
int main(void){
  expect(tc_api_message_line(1, 0, "prover", "hello team"),
         "#1 prover: hello team\n");
  expect(tc_api_message_line(2, 1, "prover", "reply to hello"),
         "#2 >1 prover: reply to hello\n");
  expect(tc_api_room_line("lab", "upgrade lab", 3),
         "lab: upgrade lab (3 messages)\n");
  expect(tc_api_agent_line("prover", "mathematics"),
         "prover (mathematics)\n");
  /* Task/order id (api-02, ui-01 #541): tasks row id after the
     status bracket, so agent/status parsing is unchanged and the
     free-text task stays last. */
  expect(tc_api_task_line(1, "prover", "order", "test task"),
         "prover [order] [task#1] test task\n");
  /* A task body that itself starts with an id-shaped field is
     preserved verbatim after the real id field. */
  expect(tc_api_task_line(42, "brainGAS", "order", "[task#9] kaj"),
         "brainGAS [order] [task#42] [task#9] kaj\n");
  /* NULL text is empty, never "(null)" or a crash. */
  expect(tc_api_message_line(9, 0, NULL, NULL), "#9 : \n");
  /* Long body: format layer has no fixed cap (api-01 bug class). */
  size_t n = 100000;
  char *body = malloc(n + 1);
  assert(body);
  memset(body, 'x', n); body[n] = 0;
  char *line = tc_api_message_line(7, 0, "api-02", body);
  assert(line && strlen(line) == n + strlen("#7 api-02: \n"));
  assert(line[strlen(line) - 1] == '\n');
  free(line); free(body);
  printf("api-format-ok\n");
  return 0;
}
