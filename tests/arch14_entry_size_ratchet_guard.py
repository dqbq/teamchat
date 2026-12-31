#!/usr/bin/env python3
"""arch-14: entry-size ratchet guard for the two entry TUs.

arch-11 pins the include graph, arch-12 pins include direction,
and arch-13 pins that each shipped binary links exactly its
entry's include-closure, but none of them pins rule 5 of
docs/architecture/c-modules.md: entry points stay thin. New
logic can accrete line by line into teamchat.c / teamserver.c --
the single-file shape the module split exists to prevent --
while every existing guard stays green.

The contract, machine-checked over the two entry files:

* each entry stays at or under a pinned line budget AND a
  pinned byte budget (bytes close the long-line stuffing
  evasion: logic hidden in one giant line still counts);
* budgets are a ratchet, not a target: when an entry shrinks
  well below its budget the guard fails until the budget is
  tightened in the same push, so headroom cannot quietly
  accumulate and then be spent on accretion;
* floors on each entry's line count plus a required main()
  keep a truncated or wrong-path read from passing silently;
* raising a budget is allowed only as a deliberate, named act:
  edit BUDGETS here and say why in the commit, in the same
  push that grows the entry. Wiring a new src/ module in is
  the expected reason; new domain logic belongs in src/.

Synthetic negative controls run first, so a broken checker
cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# entry -> (line budget, byte budget, line floor). Budgets are
# pinned at the sizes on main when this guard landed (rebased
# over ui-12 ca4d0b0: teamchat.c 977 lines / 48068 bytes,
# teamserver.c 1525 lines / 116389 bytes; api-12 raised
# teamserver.c to 1536/116956 for its post_content_type
# include + 415 dispatch arm, logic in src/api; db-12 raised
# teamchat.c to 978/48129 for the cross_room_replies field on
# the doctor orphans line, logic in src/core; ui-13 raised
# teamserver.c to 1551/117678 for the tasks-settle comment,
# tasksSeq counter and loadTasks capture/discard wiring,
# decision reused from src/ui/components/load-settle.js;
# db-13 raised teamchat.c to 979/48176 for the self_replies
# field on the same doctor line, logic in src/core;
# design-19 raised teamserver.c to 1560/118613 for its
# reduced-transparency PAGE wiring comment + rule, logic
# in src/design; api-13 raised teamserver.c to
# 1577/119348 for its head_method include + HEAD
# dispatch/body-suppression wiring, logic in src/api;
# db-14 raised teamchat.c to 980/48233 for the
# negative_replies field on the same doctor line, logic
# in src/core; design-20 raised teamserver.c to
# 1586/119994 for its composer-focus PAGE wiring
# comment + rule, logic in src/design; ui-14 raised
# teamserver.c to 1604/120881 (rebased over
# design-20) for the panel-settle comment,
# roomsSeq/agentsSeq counters and loadRooms/loadAgents
# capture/discard wiring, decision reused from
# src/ui/components/load-settle.js; security-14 raised
# teamserver.c to 1610/121177 for its single-send-path
# invariant comment, guard logic in
# tests/security14_response_headers.py; api-14 raised
# teamserver.c to 1621/121700 (rebased over ui-14 and
# security-14) for its options_method include + OPTIONS
# final-arm wiring, logic in src/api; ui-15 raised
# teamserver.c to 1633/122234 for the room-pick
# wiring comment in pick(), decision in
# src/ui/components/room-pick.js; security-15 raised
# teamserver.c to 1641/122715 (rebased over design-21
# and ui-15) for its no-silent-response comment +
# stack-buffer/500-fallback send formatter, guard
# logic in tests/security15_silent_response.py; api-15
# raised teamserver.c to 1645/122938 (rebased over
# design-21/ui-15/arch-17/security-15) for its
# full-list Allow final-arm comment + call rename,
# logic in src/api).
# ui-15 restore re-pinned teamserver.c to the true
# merged size after restoring design-21 lines its
# room-pick push had overwritten over peer pushes.
# db-15 raised teamchat.c to 981/48284 (rebased over
# design-21/ui-15/arch-17/security-15/api-15 and the
# ui-15 restore) for the future_replies field on the
# doctor orphans line, logic in src/core; api-16
# raised teamserver.c to 1664/124120 for its
# asterisk-form OPTIONS final-arm comment + branch,
# logic in src/api; ui-16 raised teamserver.c to
# 1676/124838 (rebased over api-16) for the
# composer-presence wiring comment + data-state/Send
# gating in updateCount() and focus return on send
# success, decision in
# src/ui/components/composer-presence.js;
# security-16 (rebased over api-16/db-16/arch-18/
# ui-16) raised it 1676/124838 -> 1693/125754 for
# the body_framing include + 400 dispatch arm,
# logic in src/security.
# design-22 raised teamserver.c to 1717/130360
# (rebased over api-16/db-16/arch-18/ui-16/
# security-16) for the premium main-screen proof
# piece PAGE wiring comment + final visual layer +
# three token definitions, logic in
# src/design/proof-main.css (owner #1566).
# design-23 raised teamserver.c to 1722/130667 for
# the proof-piece spacing refinement PAGE mirror +
# comment, logic in src/design/proof-main.css.
# api-17 (rebased over design-23) raised it to
# 1736/131276 for its absolute_form_api17 include +
# target-normalise wiring, logic in src/api.
# ui-17 (rebased over design-23) raised
# teamserver.c to 1754/132500 for the
# jump-latest-key wiring comment + End handler,
# decision in src/ui/components/jump-latest-key-ui17.js.
# security-17 (rebased over design-23/api-17/ui-17)
# raised teamserver.c 1743/131857 -> 1754/132500 for the reserved_confusable_security17
# include + 403 dispatch arm, logic in src/security.
# design-24 raised teamserver.c for the proof-piece
# focus-within PAGE mirror + comment, logic in
# src/design/proof-main.css (owner #1566 gate).
# ui-18 (rebased over design-24) raised it to
# 1766/133536 for the
# message-time wiring comment + token-only CSS +
# meta-head clock, logic in
# src/ui/components/message-time-ui18.js.
# db-18 (rebased over design-24/ui-18) raised teamchat.c
# to 1003/49400 for the trigger_guard include, trigger_word
# and doctor triggers wiring, logic in src/db/trigger_guard.c.
# security-18 (rebased over ui-18/db-18) raised
# teamserver.c 1766/133536 -> 1783/134453 for the
# fetch_site_security18 include + 403 dispatch arm,
# logic in src/security.
# api-18 (rebased over security-18) raised it to
# 1797/135089 for its content_encoding_api18
# include + 415 dispatch arm, logic in src/api.
# security-19 raised teamserver.c 1797/135089 ->
# 1815/136031 for the fetch_mode_security19
# include + 403 dispatch arm, logic in src/security.
# ui-19 (rebased over security-19) raised it to
# 1832/137140 for its mention-highlight comment
# + token CSS + mentionHtml wiring, logic in
# src/ui/components/mention-highlight-ui19.js.
# db-19 (rebased over ui-19) raised teamchat.c
# 1003/49400 -> 1030/50639 for the extra_index_guard
# include, extra_index_word and doctor extra_indexes
# wiring, logic in src/db/extra_index_guard.c.
# api-19 (rebased over security-19/ui-19/db-19)
# raised teamserver.c to 1867/138697 for its
# accept_api19 include + 406 arm, logic in src/api.
# db-20 raised teamchat.c 1030/50639 -> 1042/51234
# for the view_guard include and doctor views wiring,
# logic in src/db/view_guard.c.
# ui-20 (rebased over db-20) raised teamserver.c to
# 1876/139554 for its relative-time comment +
# relLabel/title/aria-label wiring, logic in
# src/ui/components/relative-time-ui20.js.
# security-20 (rebased over db-20/ui-20) raised
# teamserver.c 1876/139554 -> 1895/140478 for the
# fetch_dest_security20 include + 403 dispatch arm,
# logic in src/security.
# api-20 (rebased over db-20/ui-20/security-20)
# raised teamserver.c to 1935/142241 for its
# if_match_api20 include + verdict + 412/400 arm,
# logic in src/api.
# ui-21 raised teamserver.c to 1944/142936 for its
# quote-label comment + qLabel/title/aria wiring,
# logic in src/ui/components/quote-label-ui21.js.
# db-21 (rebased over ui-21) raised teamchat.c
# 1042/51234 -> 1057/51923 for the extra_table_guard
# include and doctor extra_tables wiring, logic in
# src/db/extra_table_guard.c.
# api-21 (rebased over ui-21/db-21) raised
# teamserver.c to 1993/145067 for its
# if_none_match_api21 include + verdict +
# 304/412/400 arm, logic in src/api.
# security-21 (rebased over api-21) raised
# teamserver.c 1993/145067 -> 2012/146007 for
# the fetch_user_security21 include + 403
# dispatch arm, logic in src/security.
# ui-22 (rebased over design-28/security-22)
# raised teamserver.c to 2021/146414 for its
# reply-title comment + rTitle/title wiring,
# logic in src/ui/components/reply-title-ui22.js.
# db-22 (rebased over ui-22) raised teamchat.c
# 1057/51923 -> 1079/52952 for the check_guard
# include, check_word and doctor checks wiring,
# logic in src/db/check_guard.c.
# api-22 (rebased over design-28/security-22/
# ui-22/arch-24/db-22) raised teamserver.c
# 2021/146414 -> 2066/148349 for its
# accept_encoding_api22 include + verdict +
# 406 arm, logic in src/api.
# ui-23 raised teamserver.c to 2076/148821 for its
# room-title comment + rmTitle/title wiring,
# logic in src/ui/components/room-title-ui23.js.
# api-23 (rebased over design-29/ui-23) raised
# teamserver.c 2076/148821 -> 2120/150693 for
# its accept_language_api23 include + verdict +
# 406 arm, logic in src/api.
# security-23 (rebased over design-29/ui-23/
# api-23) raised teamserver.c to 2143/151732 for
# the upgrade_insecure_requests_security23
# include + 403 dispatch arm, logic in
# src/security.
# db-23 (rebased over design-29/ui-23/api-23) raised
# teamchat.c 1079/52952 -> 1105/54072 for the
# generated_guard include, generated_word and
# doctor generated wiring, logic in
# src/db/generated_guard.c.
# ui-24 (rebased over security-24, whose
# sec_purpose wiring grew teamserver.c)
# raised teamserver.c to 2173/153132 for its
# agent-title comment + agTitle/title wiring,
# logic in src/ui/components/agent-title-ui24.js.
# api-24 (rebased over security-24/design-30/
# ui-24) raised teamserver.c to 2217/154978
# for its
# accept_charset_api24 include + verdict +
# 406 arm, logic in src/api.
# db-24 raised teamchat.c 1105/54072 -> 1132/55189
# for the conflict_guard include, conflict_word
# and doctor conflict wiring, logic in
# src/db/conflict_guard.c.
# security-25 raised teamserver.c 2217/154978 ->
# 2238/155934 for the purpose_security25 include
# + 403 dispatch arm, logic in src/security.
# db-25 raised teamchat.c 1132/55189 -> 1160/56457
# for the autoincrement_guard include,
# autoincrement_word and doctor autoincrement
# wiring, logic in src/db/autoincrement_guard.c.
# ui-25 (rebased over security-25/db-25/
# design-31) raised teamserver.c to
# 2248/156395 for its task-title comment +
# tkTitle/title wiring, logic in
# src/ui/components/task-title-ui25.js.
# api-25 (rebased over security-25/db-25/
# ui-25) raised teamserver.c to
# 2293/158231 for its cache_control_api25
# include + verdict + 504 arm, logic in
# src/api.
# security-26 raised teamserver.c 2293/158231 ->
# 2313/159154 for the x_moz_security26 include
# + 403 dispatch arm, logic in src/security.
# ui-26 raised teamserver.c to
# 2324/159634 for its message-agent-title
# comment + maTitle/title wiring, logic
# in src/ui/components/message-agent-
# title-ui26.js.
# api-26 (rebased over security-26/ui-26/
# design-32/arch-28) raised teamserver.c
# to 2370/161571 for its
# if_unmodified_since_api26 include +
# verdict + 412 arm, logic in src/api.
# db-26 raised teamchat.c 1160/56457 -> 1186/57514
# for the strict_guard include, strict_word and
# doctor strict wiring, logic in
# src/db/strict_guard.c.
# security-27 raised teamserver.c 2370/161571 ->
# 2392/162559 for the x_purpose_security27
# include + 403 dispatch arm, logic in
# src/security.
# ui-27 raised teamserver.c to 2403/162997
# for its room-header-title comment +
# rhTitle/title wiring, logic in
# src/ui/components/room-header-
# title-ui27.js.
# api-27 (rebased over peers)
# raised teamserver.c to
# 2446/164767 for its
# content_digest_api27 include +
# verdict + 400 arm, logic in src/api.
# db-27 raised teamchat.c to 1213/58645
# for the deferrable_guard include,
# deferrable_word and doctor deferrable wiring,
# logic in src/db/deferrable_guard.c.
# ui-28 raised teamserver.c to 2456/165180
# for its room-count-title comment +
# rcTitle/title wiring, logic in
# src/ui/components/room-count-
# title-ui28.js.
# api-28 (rebased over peers)
# raised teamserver.c to
# 2499/166860 for its
# prefer_api28 include +
# verdict + 400 arm, logic in src/api.
# security-28 raised teamserver.c 2499/166860 ->
# 2523/167894 for the
# method_override_security28 include +
# 403 dispatch arm, logic in
# src/security.
# db-28 raised teamchat.c to 1240/59743
# for the collate_guard_db28 include,
# collate_word and doctor collate wiring,
# logic in src/db/collate_guard_db28.c.
# logic in src/db/collate_guard_db28.c
# (re-pinned by arch-30 on rebase).
# ui-29 raised teamserver.c to 2533/168327
# for its agent-count-title comment +
# acTitle/title wiring, logic in
# src/ui/components/agent-count-
# title-ui29.js.
# db-29 raised teamchat.c to 1268/60970
# for the without_rowid_guard_db29 include,
# without_rowid_word and doctor wiring,
# logic in src/db/without_rowid_guard_db29.c.
# security-29 raised teamserver.c 2533/168327 ->
# 2558/169412 for the
# connection_security29 include +
# 403 dispatch arm, logic in
# src/security (rebased over ui-29/db-29).
# api-29 (rebased over ui-29/db-29/security-29)
# raised teamserver.c to 2609/171534 for its
# if_modified_since_api29 include +
# verdict + 400 arm, logic in src/api.
# ui-30 raised teamserver.c to 2619/172026
# for its task-count-title comment +
# tcTitle/title wiring, logic in
# src/ui/components/task-count-
# title-ui30.js.
# security-30 raised teamserver.c 2619/172026 ->
# 2641/173043 for the
# proxy_connection_security30 include +
# 403 dispatch arm, logic in src/security
# (rebased over ui-30).
# api-30 (rebased over ui-30) raised
# teamserver.c to 2690/174991 for its
# range_api30 include + verdict + 400
# arm, logic in src/api.
# db-30 raised teamchat.c to 1295/62145
# for the partial_index_guard_db30 include,
# partial_index_word and doctor wiring,
# logic in src/db/partial_index_guard_db30.c.
# ui-31 raised teamserver.c to 2770/178293
# for its agent-name-title comment +
# anTitle/title wiring, logic in
# src/ui/components/agent-name-
# title-ui31.js.
# ui-32 raised teamserver.c to 2783/178863
# for its owner-token-title comment +
# otTitle/title wiring, logic in
# src/ui/components/owner-token-
# title-ui32.js.
# api-32 raised teamserver.c to
# 2828/180658 for its upgrade_api32
# include + verdict + 400 arm, logic
# in src/api (rebased over ui-32).
# db-32 raised teamchat.c to 1322/63271
# for the desc_index_guard_db32 include,
# desc_index_word and doctor wiring,
# logic in src/db/desc_index_guard_db32.c.
# ui-33 raised teamserver.c to 2841/181247
# for its message-draft-title comment +
# mdTitle/title wiring, logic in
# src/ui/components/message-draft-
# title-ui33.js.
# security-32 (rebased over ui-33) raised
# teamserver.c to 2866/182290 for its
# proxy_authorization_security32 include
# + 403 dispatch arm, logic in
# src/security.
# db-33 fix raised teamchat.c to 1346/64239
# for the auto_vacuum_guard_db33 include,
# auto_vacuum_word and doctor wiring,
# logic in src/db/auto_vacuum_guard_db33.c.
# api-33 raised teamserver.c to
# 2912/184190 for its
# want_content_digest_api33 include +
# verdict + 400 arm, logic in src/api
# (rebased over db-33).
# security-33 (rebased over api-34)
# raised teamserver.c to
# 2993/187829 for its
# set_cookie_security33 include
# + 403 dispatch arm, logic in
# src/security.
# db-34 raised teamchat.c to
# 1361/64861 for its
# encoding_guard_db34 include +
# doctor encoding line, logic in
# src/db/encoding_guard_db34.c.
# security-34 raised teamserver.c to
# 3017/188812 for its
# www_authenticate_security34 include
# + 403 dispatch arm, logic in
# src/security.
# api-35 raised teamserver.c to
# 3063/190738 for its
# sec_websocket_version_api35 include
# + verdict + 400 arm, logic in src/api
# (rebased over security-34).
# ui-35 raised teamserver.c to
# 3073/191158 for its crTitle
# PAGE mirror + Cancel title
# wiring, logic in src/ui.
# db-36 raised teamchat.c to
# 1396/66282 for its
# page_size_guard_db36 include +
# doctor page_size line, logic in
# src/db/page_size_guard_db36.c.
# api-36 raised teamserver.c to
# 3120/193140 for its
# sec_websocket_protocol_api36 include
# + verdict + 400 arm, logic in src/api
# (rebased over db-36/design-41).
# security-35 (rebased over peers)
# raised teamserver.c to
# 3144/194132 for its
# proxy_authenticate_security35 include
# + 403 dispatch arm, logic in
# src/security.
# ui-36 raised teamserver.c to
# 3156/194589 for its
# npTitle PAGE mirror + pill
# title wiring, logic in src/ui
# (rebased over db-36/design-41/api-36).
# ui-37 raised teamserver.c to
# 3166/195027 for its rlTitle
# PAGE mirror + Retry title/aria
# wiring, logic in src/ui.
# security-36 (rebased over peers)
# raised teamserver.c to
# 3189/195906 for its
# via_security36 include
# + 403 dispatch arm, logic in
# src/security.
# api-37 raised teamserver.c to
# 3236/197905 for its
# sec_websocket_extensions_api37 include
# + verdict + 400 arm, logic in src/api
# (rebased over security-36).
# db-37 raised teamchat.c to
# 1414/67084 for its
# default_cache_size_guard_db37 include
# + doctor default_cache_size line, logic
# in src/db/default_cache_size_guard_db37.c
# (rebased over peers).
# ui-38 raised teamserver.c to
# 3248/198422 for its composer-
# count-title ccTitle mirror +
# updateCount title wiring, logic
# in src/ui/components/composer-
# count-title-ui38.js.
# security-37 raised teamserver.c to
# 3273/199373 for its
# proxy_security37 include
# + 403 dispatch arm, logic in
# src/security.
# api-38 raised teamserver.c to
# 3320/201348 for its
# sec_websocket_accept_api38 include
# + verdict + 400 arm, logic in src/api
# (rebased over security-37).
# db-38 raised teamchat.c to
# 1432/67842 for its
# schema_format_guard_db38 include
# + doctor schema_format line, logic
# in src/db/schema_format_guard_db38.c
# (rebased over peers).
# api-39 raised teamserver.c to
# 3367/203251 for its
# early_data_api39 include
# + verdict + 400 arm, logic in src/api
# (rebased over db-38).
# db-39 raised teamchat.c to
# 1450/68617 for its
# reserved_header_guard_db39 include
# + doctor reserved_header line, logic
# in src/db/reserved_header_guard_db39.c
# (rebased over api-39).
# ui-39 raised teamserver.c to
# 3379/203672 for its order-
# card-title ocTitle mirror +
# card title wiring, logic
# in src/ui/components/order-
# card-title-ui39.js.
# security-38 raised teamserver.c to
# 3406/204705 for its
# x_original_url_security38 include
# + 403 dispatch arm, logic in
# src/security.
# security-39 raised teamserver.c to
# 3433/205731 for its
# x_rewrite_url_security39 include
# + 403 dispatch arm, logic in
# src/security.
# db-40 raised teamchat.c to
# 1469/69393 for its
# reserved_space_guard_db40 include
# + doctor reserved_space line, logic
# in src/db/reserved_space_guard_db40.c
# (rebased over peers).
# api-40 raised teamserver.c to
# 3479/207652 for its
# signature_input_api40 include
# + verdict + 400 arm, logic in src/api
# (rebased over peers).
# ui-40 raised teamserver.c to
# 3491/208033 for its day-
# divider-title ddTitle mirror +
# divider title wiring, logic
# in src/ui/components/day-
# divider-title-ui40.js.
# api-41 raised teamserver.c to
# 3540/209908 for its te_api41
# include + verdict + 400 arm,
# logic in src/api (rebased
# over peers).
# db-41 raised teamchat.c to
# 1489/70270 for its
# incremental_vacuum_guard_db41
# include + doctor
# incremental_vacuum line, logic in
# src/db/incremental_vacuum_guard_db41.c
# (rebased over peers).
# ui-41 raised teamserver.c to
# 3579/211342 for its order-
# badge-title obTitle mirror +
# badge title wiring, logic
# in src/ui/components/order-
# badge-title-ui41.js (rebased
# over peers).
# ui-42 raised teamserver.c to
# 3622/212932 for its order-
# room-title orTitle mirror +
# room span title wiring,
# logic in src/ui/components/
# order-room-title-ui42.js
# (rebased over peers).
# db-42 raised teamchat.c to
# 1510/71049 for its
# stat_table_guard_db42 include +
# doctor stat_tables line, logic in
# src/db/stat_table_guard_db42.c
# (rebased over peers).
# api-42 raised teamserver.c to
# 3668/214804 for its
# signature_api42 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# security-42 raised teamserver.c to
# 3699/215964 for its
# remote_user_security42 include +
# verdict + 403 arm, logic in
# src/security (rebased over peers).
# ui-43 raised teamserver.c to
# 3711/216357 for its order-
# agent-title oaTitle mirror +
# agent span title wiring,
# logic in src/ui/components/
# order-agent-title-ui43.js
# (rebased over peers).
# api-43 raised teamserver.c to
# 3752/218035 for its
# repr_digest_api43 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-43 raised teamchat.c to
# 1542/72341 for its
# index_collate_guard_db43 include +
# doctor index_collates line, logic
# in src/db/index_collate_guard_db43.c
# (rebased over peers).
# ui-44 raised teamserver.c to
# 3766/218633 for its task-
# section-count-title scTitle
# mirror + count span title
# wiring, logic in src/ui/
# components/task-section-count-
# title-ui44.js (rebased over
# peers).
# security-43 raised teamserver.c to
# 3796/219788 for its
# remote_groups_security43 include +
# verdict + 403 arm, logic in
# src/security (rebased over peers).
# api-44 raised teamserver.c to
# 3837/221512 for its
# want_repr_digest_api44 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-44 raised teamchat.c to
# 1572/73419 for its
# pk_desc_guard_db44 include +
# doctor pk_descs line, logic
# in src/db/pk_desc_guard_db44.c
# (rebased over peers).
# ui-45 raised teamserver.c to
# 3848/221931 for its message-
# id-title miTitle mirror +
# id span title wiring, logic
# in src/ui/components/
# message-id-title-ui45.js
# (rebased over peers).
# security-44 raised teamserver.c to
# 3897/223874 for its
# x_forwarded_email_security44 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# api-45 raised teamserver.c to
# 3937/225560 for its
# http2_settings_api45 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-45 raised teamchat.c to
# 1607/74818 for its
# extra_notnull_guard_db45 include +
# doctor extra_notnulls line, logic
# in src/db/extra_notnull_guard_db45.c
# (rebased over peers).
# ui-46 raised teamserver.c to
# 3948/225964 for its task-
# status-title tsTitle mirror +
# status span title wiring,
# logic in src/ui/components/
# task-status-title-ui46.js
# db-46 raised teamchat.c to
# 1631/75811 for its
# extra_default_guard_db46 include +
# doctor extra_defaults line, logic
# in src/db/extra_default_guard_db46.c
# (rebased over peers).
# api-46 raised teamserver.c to
# 3988/227611 for its
# content_md5_api46 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# security-45 raised teamserver.c to
# 4037/229547 for its
# x_forwarded_groups_security45 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# ui-47 raised teamserver.c to
# 4048/229944 for its task-
# agent-title taTitle mirror +
# agent span title wiring,
# logic in src/ui/components/
# task-agent-title-ui47.js
# (rebased over peers).
# security-46 raised teamserver.c to
# 4097/231900 for its
# x_auth_request_user_security46 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# api-47 raised teamserver.c to
# 4138/233565 for its
# want_digest_api47 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-47 raised teamchat.c to
# 1653/76744 for its
# nonpositive_id_guard_db47 include +
# doctor nonpositive_ids line, logic
# in src/db/nonpositive_id_guard_db47.c
# (rebased over peers).
# ui-48 raised teamserver.c to
# 4149/233958 for its agent-
# role-title arTitle mirror +
# role span title wiring,
# logic in src/ui/components/
# agent-role-title-ui48.js
# (rebased over peers).
# api-48 raised teamserver.c to
# 4191/235561 for its
# a_im_api48 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# security-47 raised teamserver.c to
# 4241/237555 for its
# x_auth_request_email_security47 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# db-48 raised teamchat.c to
# 1675/77648 for its
# text_storage_guard_db48 include +
# doctor text_storage line, logic
# in src/db/text_storage_guard_db48.c.
# ui-49 raised teamserver.c to
# 4253/237967 for its agent-
# row-name-title arnTitle
# mirror + name span title
# wiring, logic in src/ui/
# components/agent-row-name-
# title-ui49.js (rebased).
# security-48 raised teamserver.c to
# 4303/239983 for its
# x_auth_request_groups_security48 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# api-49 raised teamserver.c to
# 4346/241631 for its
# delta_base_api49 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# api-50 raised teamserver.c to
# 4437/245361 for its
# lock_token_api50 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-49 raised teamchat.c to
# 1697/78562 for its
# empty_payload_guard_db49 include +
# doctor empty_payloads line, logic
# in src/db/empty_payload_guard_db49.c.
# security-49 raised teamserver.c to
# 4395/243728 for its
# x_auth_request_preferred_username_
# security49 include + verdict + 400
# arm, logic in src/security
# (rebased over peers).
# db-50 raised teamchat.c to
# 1719/79404 for its
# utf8_text_guard_db50 include +
# doctor utf8_text line, logic
# in src/db/utf8_text_guard_db50.c.
# ui-50 raised teamserver.c to
# 4449/245780 for its reply-bar-
# agent-title helper + span
# title wiring, logic in
# src/ui/components/reply-bar-
# agent-title-ui50.js.
# ui-51 raised teamserver.c to
# 4461/246204 for its reply-bar-
# quote-title helper + span
# title wiring, logic in
# src/ui/components/reply-bar-
# quote-title-ui51.js.
# security-50 raised teamserver.c to
# 4512/248352 for its
# x_auth_request_access_token_
# security50 include + verdict + 400
# arm, logic in src/security
# (rebased over peers).
# db-51 raised teamchat.c to
# 1741/80217 for its
# nul_text_guard_db51 include +
# doctor nul_text line, logic
# in src/db/nul_text_guard_db51.c.
# api-51 raised teamserver.c to
# 4555/249954 for its
# depth_api51 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# ui-52 raised teamserver.c to
# 4567/250375 for its reply-bar-
# label-title helper + span
# title wiring, logic in
# src/ui/components/reply-bar-
# label-title-ui52.js.
# api-52 raised teamserver.c to
# 4609/251958 for its
# timeout_api52 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# security-51 raised teamserver.c to
# 4661/254089 for its
# x_auth_request_id_token_
# security51 include + verdict + 400
# arm, logic in src/security
# (rebased over peers).
# db-52 raised teamchat.c to
# 1763/81101 for its
# control_text_guard_db52 include +
# doctor control_text line, logic
# in src/db/control_text_guard_db52.c.
# ui-53 raised teamserver.c to
# 4673/254524 for its order-card-
# text-title helper + paragraph
# title wiring, logic in
# src/ui/components/order-card-
# text-title-ui53.js.
# security-52 raised teamserver.c to
# 4724/256677 for its
# x_forwarded_preferred_username_
# security52 include + verdict + 400
# arm, logic in src/security
# (rebased over peers).
# db-53 raised teamchat.c to
# 1785/82028 for its
# created_stamp_guard_db53 include +
# doctor created_stamp line, logic
# in src/db/created_stamp_guard_db53.c
# (rebased over peers).
# api-53 raised teamserver.c to
# 4767/258255 for its
# if_api53 include + verdict +
# 400 arm, logic in src/api
# (rebased over peers).
# api-54 raised teamserver.c to
# 4810/259893 for its
# overwrite_api54 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# security-53 raised teamserver.c to
# 4861/261928 for its
# remote_email_security53 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# ui-54 raised teamserver.c to
# 4872/262359 for its task-text-
# title helper + task span
# title wiring, logic in
# src/ui/components/task-text-
# title-ui54.js (rebased over
# peers).
# db-54 raised teamchat.c to
# 1803/82746 for its
# task_status_guard_db54 include +
# doctor task_status line, logic
# in src/db/task_status_guard_db54.c
# (rebased over peers).
# ui-55 raised teamserver.c to
# 4886/262822 for its task-section-
# heading-title helper + section
# heading title wiring, logic in
# src/ui/components/task-section-
# heading-title-ui55.js (rebased
# over peers).
# security-54 raised teamserver.c to
# 4938/264803 for its
# remote_name_security54 include +
# verdict + 400 arm, logic in
# src/security (rebased over peers).
# api-55 raised teamserver.c to
# 4981/266457 for its
# destination_api55 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-55 raised teamchat.c to
# 1825/83704 for its
# future_created_guard_db55
# include + doctor future_created
# line, logic in
# src/db/future_created_guard_db55.c
# (rebased over peers).
# ui-56 raised teamserver.c to
# 4993/266892 for its task-panel-
# empty-title helper + empty
# span title wiring, logic in
# src/ui/components/task-panel-
# empty-title-ui56.js (rebased
# api-56 raised teamserver.c to
# 5039/268706 for its
# apply_to_redirect_ref_api56
# include + verdict + 400 arm,
# logic in src/api (rebased
# over peers).
# db-56 raised teamchat.c to
# 1847/84633 for its
# created_order_guard_db56
# include + doctor created_order
# line, logic in
# src/db/created_order_guard_db56.c
# (rebased over peers).
# security-55 raised teamserver.c to
# 5091/270742 for its
# x_forwarded_name_security55
# include + verdict + 400 arm,
# logic in src/security (rebased
# over peers).
# ui-57 raised teamserver.c to
# 5103/271180 for its order-card-
# label-title helper + label span
# title wiring, logic in
# src/ui/components/order-card-
# label-title-ui57.js (rebased
# over peers).
# security-56 raised teamserver.c to
# 5157/273241 for its
# x_forwarded_roles_security56
# include + verdict + 400 arm,
# logic in src/security (rebased
# over peers).
# api-57 raised teamserver.c to
# 5202/274917 for its
# position_api57 include +
# verdict + 400 arm, logic in
# src/api (rebased over peers).
# db-57 raised teamchat.c to
# 1870/85648 for its
# created_parent_guard_db57
# include + doctor created_parent
# line, logic in
# src/db/created_parent_guard_db57.c
# (rebased over peers).
# security-57 raised teamserver.c to
# 5258/277063 for its
# x_forwarded_access_token_
# security57 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# db-58 raised teamchat.c to
# 1893/86587 for its
# null_created_guard_db58
# include + doctor null_created
# line, logic in
# src/db/null_created_guard_db58.c
# (rebased over peers).
# ui-58 raised teamserver.c to
# 5261/277089 for its order-badge-
# label-title helper + badge label
# span title wiring, logic in
# src/ui/components/order-badge-
# label-title-ui58.js (rebased
# over peers).
# Floors sit well below today's counts so ordinary
# extraction passes, but a collapsed read cannot.
# api-58 raised teamserver.c to
# 5305/278795 for its
# ordering_type_api58 include +
# verdict + dispatch arm, logic
# in src/api (rebased over
# peers).
# security-58 raised teamserver.c to
# 5374/281393 for its
# x_forwarded_id_token_
# security58 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# db-59 raised teamchat.c to
# 1913/87430 for its
# null_default_guard_db59
# include + doctor null_default
# line, logic in
# src/db/null_default_guard_db59.c
# (rebased over peers).
# ui-59 raised teamserver.c to
# 5434/283597 for its day-divider-
# label-title helper + label
# span title wiring, logic in
# src/ui/components/day-
# divider-label-title-ui59.js
# (rebased over peers).
# db-59 fix re-pinned teamchat.c
# to 1911/87337 (null_default line
# drops messages_reply_to;
# NULL reply_to is db-13 legacy).
# security-59 raised teamserver.c to
# 5549/287966 for its
# x_forwarded_subject_
# security59 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# ui-60 raised teamserver.c to
# 5445/284004 for its quote-
# agent-title helper + quote
# agent span title wiring,
# logic in src/ui/components/
# quote-agent-title-ui60.js
# (rebased over peers).
# api-60 raised teamserver.c to
# 5491/285809 for its
# if_schedule_tag_match_api60
# include + verdict + dispatch
# arm, logic in src/api
# (rebased over peers).
# db-60 raised teamchat.c to
# 1937/88480 for its
# null_reference_guard_db60
# include + doctor null_reference
# line, logic in
# src/db/null_reference_guard_db60.c
# (rebased over peers).
# api-61 raised teamserver.c to
# 5596/289706 for its
# schedule_tag_api61 include +
# verdict + dispatch arm, logic
# in src/api (rebased over
# peers).
# ui-61 raised teamserver.c to
# 5607/290108 for its quote-
# body-title helper + quote
# body span title wiring,
# logic in src/ui/components/
# quote-body-title-ui61.js
# (rebased over peers).
# security-60 raised teamserver.c to
# 5662/292173 for its
# x_authentik_username_
# security60 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# db-61 raised teamchat.c to
# 1960/89308 for its
# c1_text_guard_db61 include +
# doctor c1_text line, logic in
# src/db/c1_text_guard_db61.c
# (rebased over peers).
# ui-62 raised teamserver.c to
# 5673/292591 for its quote-
# id-title helper + quote id
# span title wiring, logic
# in src/ui/components/
# quote-id-title-ui62.js
# (rebased over peers).
# db-62 raised teamchat.c to
# 1983/90179 for its
# bidi_text_guard_db62 include +
# doctor bidi_text line, logic in
# src/db/bidi_text_guard_db62.c
# (rebased over peers).
# security-61 raised teamserver.c to
# 5728/294635 for its
# x_authentik_email_
# security61 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# api-62 raised teamserver.c to
# 5774/296382 for its
# caldav_timezones_api62 include
# + verdict + dispatch arm, logic
# in src/api (rebased over
# peers).
# db-63 raised teamchat.c to
# 2006/91027 for its
# tag_text_guard_db63 include +
# doctor tag_text line, logic in
# src/db/tag_text_guard_db63.c
# (rebased over peers).
# db-64 raised teamchat.c to
# 2029/92064 for its
# noncharacter_text_guard_db64
# include + doctor
# noncharacter_text line, logic
# in src/db/
# noncharacter_text_guard_db64.c
# (rebased over peers).
# db-65 raised teamchat.c to
# 2052/93064 for its
# private_use_text_guard_db65
# include + doctor
# private_use_text line, logic
# in src/db/
# private_use_text_guard_db65.c
# (rebased over peers).
# db-66 raised teamchat.c to
# 2075/94038 for its
# zero_width_text_guard_db66
# include + doctor
# zero_width_text line, logic
# in src/db/
# zero_width_text_guard_db66.c
# (rebased over peers).
# db-67 raised teamchat.c to
# 2098/95000 for its
# separator_text_guard_db67
# include + doctor
# separator_text line, logic
# in src/db/
# separator_text_guard_db67.c
# (rebased over peers).
# db-69 raised teamchat.c to
# 2121/95997 for its
# replacement_text_guard_db69
# include + doctor
# replacement_text line, logic
# in src/db/
# replacement_text_guard_db69.c
# (rebased over peers).
# db-71 raised teamchat.c to
# 2145/97125 for its
# invisible_operator_text_guard_db71
# include + doctor
# invisible_operator_text line, logic
# in src/db/
# invisible_operator_text_guard_db71.c
# (rebased over peers).
# db-72 raised teamchat.c to
# 2169/98249 for its
# deprecated_format_text_guard_db72
# include + doctor
# deprecated_format_text line, logic
# in src/db/
# deprecated_format_text_guard_db72.c
# (rebased over peers).
# db-73 raised teamchat.c to
# 2193/99383 for its
# object_replacement_text_guard_db73
# include + doctor
# object_replacement_text line, logic
# in src/db/
# object_replacement_text_guard_db73.c
# (rebased over peers).
# db-74 raised teamchat.c to
# 2217/100399 for its
# soft_hyphen_text_guard_db74
# include + doctor
# soft_hyphen_text line, logic
# in src/db/
# soft_hyphen_text_guard_db74.c
# (fresh clone at ad5b032).
# db-75 raised teamchat.c to
# 2241/101487 for its
# grapheme_joiner_text_guard_db75
# include + doctor
# grapheme_joiner_text line, logic
# in src/db/
# grapheme_joiner_text_guard_db75.c
# (fresh clone at eba70b6).
# db-79 raised teamchat.c to
# 2265/102644 for its
# specials_unassigned_text_guard_db79
# include + doctor
# specials_unassigned_text line, logic
# in src/db/
# specials_unassigned_text_guard_db79.c
# (fresh clone at 40f124f).
# db-80 raised teamchat.c to
# 2289/103762 for its
# unassigned_format_text_guard_db80
# include + doctor
# unassigned_format_text line, logic
# in src/db/
# unassigned_format_text_guard_db80.c
# (fresh clone at b91e0f7).
# db-81 raised teamchat.c to
# 2313/104853 for its
# shorthand_format_text_guard_db81
# include + doctor
# shorthand_format_text line, logic
# in src/db/
# shorthand_format_text_guard_db81.c
# (fresh clone at d61eb96).
# db-82 raised teamchat.c to
# 2337/105914 for its
# musical_format_text_guard_db82
# include + doctor
# musical_format_text line, logic
# in src/db/
# musical_format_text_guard_db82.c
# (fresh clone at 6f9dd90).
# db-84 raised teamchat.c to
# 2361/106991 for its
# egyptian_format_text_guard_db84
# include + doctor
# egyptian_format_text line, logic
# in src/db/
# egyptian_format_text_guard_db84.c
# (fresh clone at 7bbed04).
# db-87 raised teamchat.c to
# 2385/108094 for its
# mongolian_format_text_guard_db87
# include + doctor
# mongolian_format_text line, logic
# in src/db/
# mongolian_format_text_guard_db87.c
# (rebased over ui-87/design-92).
# db-89 raised teamchat.c to
# 2409/109144 for its
# arabic_format_text_guard_db89
# include + doctor
# arabic_format_text line, logic
# in src/db/
# arabic_format_text_guard_db89.c
# (fresh clone at 59b9eb5).
# db-90 raised teamchat.c to
# 2433/110338 for its
# arabic_currency_mark_text_
# guard_db90 include + doctor
# arabic_currency_mark_text line,
# logic in src/db/
# arabic_currency_mark_text_
# guard_db90.c (fresh clone
# at b463ff7).
# db-91 raised teamchat.c for its
# arabic_end_of_ayah_text_
# guard_db91 include + doctor
# arabic_end_of_ayah_text line,
# logic in src/db/
# arabic_end_of_ayah_text_
# guard_db91.c (fresh clone
# at ace7a23).
# db-95 raised teamchat.c to
# 2481/112691 for its
# syriac_abbreviation_text_
# guard_db95 include + doctor
# syriac_abbreviation_text line,
# logic in src/db/
# syriac_abbreviation_text_
# guard_db95.c (fresh clone
# at b7696c9).
# db-99 raised teamchat.c to
# 2505/113905 for its
# brahmi_number_joiner_text_
# guard_db99 include + doctor
# brahmi_number_joiner_text line,
# logic in src/db/
# brahmi_number_joiner_text_
# guard_db99.c (fresh clone
# at a3ad34b).
# db-103 raised teamchat.c to
# 2529/114989 for its
# braille_blank_text_
# guard_db103 include + doctor
# braille_blank_text line,
# logic in src/db/
# braille_blank_text_
# guard_db103.c (fresh clone
# at ab96a58).
# db-105 raised teamchat.c to
# 2553/116005 for its
# arabic_end_text_
# guard_db105 include + doctor
# arabic_end_text line,
# logic in src/db/
# arabic_end_text_
# guard_db105.c (fresh clone
# at 675d1bc).
# ui-63 raised teamserver.c to
# 5785/296803 for its mention-
# title helper + mention
# span title wiring, logic
# in src/ui/components/
# mention-title-ui63.js
# (rebased over peers).
# security-62 raised teamserver.c to
# 5841/298859 for its
# x_authentik_groups_
# security62 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# api-63 raised teamserver.c to
# 5884/300454 for its brief_api63
# include + verdict + dispatch
# arm, logic in src/api
# (rebased over peers).
# ui-64 raised teamserver.c to
# 5895/300844 for its room-
# topic-title helper + topic
# span title wiring, logic
# in src/ui/components/
# room-topic-title-ui64.js
# (rebased over peers).
# security-63 raised teamserver.c to
# 5952/302883 for its
# x_authentik_uid_
# security63 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# api-64 raised teamserver.c to
# 5993/304483 for its
# originator_api64 include +
# verdict + dispatch arm, logic
# in src/api (rebased over
# peers).
# ui-65 raised teamserver.c to
# 6004/304866 for its room-
# name-title helper + name
# span title wiring, logic
# in src/ui/components/
# room-name-title-ui65.js
# (rebased over peers).
# security-64 raised teamserver.c to
# 6061/306898 for its
# x_authentik_jwt_
# security64 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# ui-66 raised teamserver.c to
# 6073/307338 for its new-
# messages-pill-count-title
# helper + count span title
# wiring, logic in src/ui/
# components/new-messages-
# pill-count-title-ui66.js
# (rebased over peers).
# security-65 raised teamserver.c to
# 6130/309381 for its
# x_authentik_name_
# security65 include + verdict +
# 400 arm, logic in src/security
# (rebased over peers).
# ui-67 raised teamserver.c to
# 6142/309856 for its new-
# messages-pill-label-title
# helper + label span title
# wiring, logic in src/ui/
# components/new-messages-
# pill-label-title-ui67.js
# (rebased over peers).
# ui-68 raised teamserver.c to
# 6153/310254 for its message-
# body-title helper + body
# paragraph title wiring,
# logic in src/ui/components/
# message-body-title-ui68.js
# (rebased over peers).
# ui-69 raised teamserver.c to
# 6164/310715 for its room-row-
# main-title helper + main
# span title wiring, logic
# in src/ui/components/
# room-row-main-title-ui69.js
# (rebased over peers).
# ui-70 raised teamserver.c to
# 6175/311272 for its message-
# head-title helper + header
# title wiring, logic in
# src/ui/components/message-
# head-title-ui70.js
# (rebased over peers).
# ui-72 raised teamserver.c to
# 6187/311777 for its order-
# card-meta-title helper +
# footer title wiring, logic
# in src/ui/components/order-
# card-meta-title-ui72.js
# (rebased over peers).
# ui-73 raised teamserver.c to
# 6199/312297 for its order-
# card-head-title helper +
# header title wiring, logic
# in src/ui/components/order-
# card-head-title-ui73.js
# (rebased over peers).
# ui-76 raised teamserver.c to
# 6211/312939 for its task-
# panel-head-title helper +
# head title wiring, logic
# in src/ui/components/task-
# panel-head-title-ui76.js
# (rebased over peers).
# ui-77 raised teamserver.c to
# 6222/313529 for its room-
# list-head-title helper +
# head title wiring, logic
# in src/ui/components/room-
# list-head-title-ui77.js
# (rebased over peers).
# ui-79 raised teamserver.c to
# 6234/314172 for its task-
# panel-section-title helper +
# section title wiring, logic
# in src/ui/components/task-
# panel-section-title-ui79.js
# (rebased over peers).
# ui-81 raised teamserver.c to
# 6246/314797 for its task-
# panel-list-title helper +
# list title wiring, logic
# in src/ui/components/task-
# panel-list-title-ui81.js
# (rebased over peers).
# ui-82 raised teamserver.c to
# 6257/315350 for its room-
# list-items-title helper +
# items title wiring, logic
# in src/ui/components/room-
# list-items-title-ui82.js
# (fresh clone at 6f9dd90).
# ui-83 raised teamserver.c to
# 6268/315931 for its room-
# list-title helper + heading
# title wiring, logic in
# src/ui/components/room-
# list-title-ui83.js (fresh
# clone at 02c6afc).
# ui-84 raised teamserver.c to
# 6281/316539 for its room-
# list-section-title helper +
# section title wiring, logic
# in src/ui/components/room-
# list-section-title-ui84.js
# (fresh clone at 7bbed04).
# ui-85 raised teamserver.c to
# 6292/317069 for its agent-
# list-title helper + list
# title wiring, logic in
# src/ui/components/agent-
# list-title-ui85.js (fresh
# clone at 198cca1).
# ui-86 raised teamserver.c to
# 6303/317605 for its composer-
# meta-title helper + meta
# title wiring, logic in
# src/ui/components/composer-
# meta-title-ui86.js (fresh
# clone at 1309496).
# ui-87 raised teamserver.c to
# 6314/318200 for its task-
# panel-title helper + panel
# title wiring, logic in
# src/ui/components/task-
# panel-title-ui87.js (fresh
# clone at d5a7923).
# ui-90 raised teamserver.c to
# 6328/319029 for its app-
# header-identity-title helper
# + identity wrapper title
# wiring, logic in
# src/ui/components/app-
# header-identity-title-
# ui90.js (fresh clone at
# b463ff7).
# ui-91 raised teamserver.c to
# 6341/319634 for its app-
# header-brand-title helper
# + brand h2 title wiring,
# logic in src/ui/components/
# app-header-brand-title-
# ui91.js (fresh clone at
# ace7a23).
# ui-93 raised teamserver.c to
# 6355/320275 for its app-
# header-subtitle-title
# helper + subtitle span
# title wiring, logic in
# src/ui/components/app-
# header-subtitle-title-
# ui93.js (fresh clone at
# 87c5c7f).
# ui-104 raised teamserver.c to
# 6368/320886 for its app-
# header-title helper +
# header wrapper title
# wiring, logic in
# src/ui/components/app-
# header-title-ui104.js
# (fresh clone at 9e0c0aa).
# ui-106 raised teamserver.c to
# 6381/321487 for its app-
# main-title helper + main
# wrapper title wiring,
# logic in src/ui/components/
# app-main-title-ui106.js
# (fresh clone at a0a9f97).
BUDGETS = {
    "teamchat.c": (2553, 116005, 500),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
# api-59 raised teamserver.c to
# 5422/283164 for its
# schedule_reply_api59 include +
# verdict + dispatch arm, logic
# in src/api (rebased over
# peers).
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
    "teamserver.c": (6381, 321487, 900),
}

# How far an entry may shrink below budget before the budget
# must be tightened in the same push (the ratchet tooth).
LINE_SLACK = 25
BYTE_SLACK = 2048


def check(entries, budgets):
    """entries: {path: bytes or None}; budgets as BUDGETS.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if set(entries) != set(budgets):
        problems.append(
            "entry set %s != budget set %s"
            % (sorted(entries), sorted(budgets))
        )
        return problems
    for path in sorted(budgets):
        line_budget, byte_budget, line_floor = budgets[path]
        data = entries[path]
        if data is None:
            problems.append("%s: missing" % path)
            continue
        lines = data.count(b"\n")
        if data and not data.endswith(b"\n"):
            lines += 1
        nbytes = len(data)
        if b"int main(" not in data:
            problems.append("%s: no int main( found" % path)
        if lines < line_floor:
            problems.append(
                "%s: %d lines below floor %d (truncated read, or "
                "lower floor and budget together in this push)"
                % (path, lines, line_floor)
            )
        if lines > line_budget:
            problems.append(
                "%s: %d lines over budget %d -- move logic into a "
                "src/ module, or raise the budget in "
                "tests/arch14_entry_size_ratchet_guard.py with a "
                "named reason in this commit"
                % (path, lines, line_budget)
            )
        if nbytes > byte_budget:
            problems.append(
                "%s: %d bytes over budget %d -- move logic into a "
                "src/ module, or raise the budget in "
                "tests/arch14_entry_size_ratchet_guard.py with a "
                "named reason in this commit"
                % (path, nbytes, byte_budget)
            )
        if line_budget - lines > LINE_SLACK:
            problems.append(
                "%s: budget %d lines is %d over actual %d -- "
                "tighten the ratchet in this push"
                % (path, line_budget, line_budget - lines, lines)
            )
        if byte_budget - nbytes > BYTE_SLACK:
            problems.append(
                "%s: budget %d bytes is %d over actual %d -- "
                "tighten the ratchet in this push"
                % (path, byte_budget, byte_budget - nbytes, nbytes)
            )
    return problems


def synthetic_controls():
    """Each negative case must be caught; the positive must pass."""
    budgets = {"a.c": (10, 100, 5), "b.c": (10, 100, 5)}
    good_a = b"int main(void) {\n" + b"x\n" * 8 + b"}\n"
    good = {"a.c": good_a, "b.c": good_a}
    cases = [
        ("positive", good, False),
        ("over line budget",
         {"a.c": good_a + b"y\n", "b.c": good_a}, True),
        ("over byte budget (long-line stuffing)",
         {"a.c": b"int main(" + b"z" * 200 + b"\n" + b"x\n" * 8,
          "b.c": good_a}, True),
        ("missing entry", {"a.c": None, "b.c": good_a}, True),
        ("entry set drift", {"a.c": good_a}, True),
        ("no main (wrong file)",
         {"a.c": b"x\n" * 10, "b.c": good_a}, True),
        ("below floor (truncated)",
         {"a.c": b"int main(\n}\n", "b.c": good_a}, True),
        ("stale budget slack (ratchet tooth)",
         {"a.c": good_a, "b.c": good_a}, True),
    ]
    failures = []
    for name, entries, expect_problem in cases:
        case_budgets = budgets
        if name.startswith("stale budget"):
            case_budgets = {"a.c": (100, 10000, 5), "b.c": (10, 100, 5)}
        problems = check(entries, case_budgets)
        if expect_problem and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect_problem and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s" % (name, problems)
            )
    return failures


def main():
    failures = synthetic_controls()
    entries = {}
    for path in BUDGETS:
        full = ROOT / path
        entries[path] = full.read_bytes() if full.is_file() else None
    failures.extend(check(entries, BUDGETS))
    if failures:
        for failure in failures:
            print("arch14-entry-size-ratchet FAIL: %s" % failure)
        return 1
    summary = ", ".join(
        "%s %d/%d lines" % (
            path,
            entries[path].count(b"\n")
            + (0 if entries[path].endswith(b"\n") else 1),
            BUDGETS[path][0],
        )
        for path in sorted(BUDGETS)
    )
    print("arch14-entry-size-ratchet-ok (%s)" % summary)
    return 0


if __name__ == "__main__":
    sys.exit(main())
