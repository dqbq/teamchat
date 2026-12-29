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
./teamchat post lab prover @1 "reply to hello"
./teamchat read lab
./teamchat evolve lab
echo OK
# JS syntax guard: loading bug came from PAGE script quoting thrice.
TEAMCHAT_DB=/tmp/teamchat-test.db ./teamserver 18099 &
SRV=$!
sleep 1
python3 - <<'PYEOF'
import re, urllib.parse, urllib.request
page = urllib.request.urlopen('http://127.0.0.1:18099/').read().decode()
script = re.search(r'<script>(.*)</script>', page, re.S).group(1)
open('/tmp/page.js','w').write(script)
for api in ('/api/rooms','/api/agents','/api/tasks?room=lab','/api/messages?room=lab'):
    body = urllib.request.urlopen('http://127.0.0.1:18099'+api).read().decode()
    assert body.strip(), api
# reply_to regression: CLI-seeded reply must keep its parent in the API format,
# and a POST /api/post reply_to must round-trip the same way.
msgs = urllib.request.urlopen('http://127.0.0.1:18099/api/messages?room=lab').read().decode()
assert '#1 prover: hello team' in msgs, msgs
assert '#2 >1 prover: reply to hello' in msgs, msgs
data = urllib.parse.urlencode({'room':'lab','agent':'prover','body':'api reply','reply_to':'1'}).encode()
urllib.request.urlopen('http://127.0.0.1:18099/api/post', data).read()
msgs = urllib.request.urlopen('http://127.0.0.1:18099/api/messages?room=lab').read().decode()
assert '#3 >1 prover: api reply' in msgs, msgs
print('reply-threading-ok')
print('api smoke ok')
PYEOF
node --check /tmp/page.js && echo js-syntax-ok
kill $SRV
