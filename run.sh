#!/bin/sh
set -eu
time cc -O2 -std=c11 -Wall -Wextra -o teamchat teamchat.c -lsqlite3
time cc -O2 -std=c11 -Wall -Wextra -o teamserver teamserver.c -lsqlite3
rm -f /tmp/teamchat-test.db; export TEAMCHAT_DB=/tmp/teamchat-test.db
./teamchat init
./teamchat agent brainGAS coordinator
./teamchat agent prover mathematics
./teamchat room lab "upgrade lab"
./teamchat assign lab prover "test task"
./teamchat post lab prover "hello team"
./teamchat read lab
./teamchat evolve lab
echo OK
