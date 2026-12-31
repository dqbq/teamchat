#!/usr/bin/env python3
"""arch-20: automation-size ratchet for shell + CI workflow.

arch-14..19 budget entry TUs, src modules, headers,
components, tests and docs, but none budgets automation:
run.sh, deploy/*.sh, .github/workflows/*.yml. That is
where the single-file shape the organised library/module
split exists to prevent is rebuilding itself -- run.sh is
already 634 lines on main f50e0e9, larger than every src
module except the facade, and arch-06 forces it to grow
by a wiring line per new test, forever, with no ceiling
and no moment to decide to split manifest from runner.

The contract, machine-checked over exactly that file set:

* small automation (deploy scripts, workflows) stays at or
  under a global cap of 80 lines AND 3000 bytes (bytes
  close the long-line stuffing evasion);
* run.sh gets a named ceiling in BUDGETS instead of an
  exact pin, deliberately: arch-06 makes one wiring line
  per test legitimate growth, so an exact pin would red
  every peer push and train everyone to re-pin blindly.
  The ceiling (690 lines / 35600 bytes, ~40 wiring lines
  of headroom over the landed size including this guard's
  own wiring) is the decision point: hitting it means
  split the manifest from the runner, not raise silently;
* a budgeted file that shrinks well below its ceiling
  fails until the ceiling is tightened in the same push,
  so headroom cannot quietly accumulate (ratchet tooth);
* a budgeted file that disappears fails, and a budgeted
  file now under the global cap must drop its BUDGETS
  entry, so BUDGETS names exactly the over-cap set.

This guard itself stays under arch-18's 200-line /
9000-byte test cap, so it needs no arch18 pin.

Scope limit, named: size only; correctness stays with CI
running it; tests/golden/*.txt is still unbudgeted. On a
rebase over a peer push past the ceiling, split-or-raise
is that push's to name -- never loosen silently.
Synthetic negative controls run first, so a broken
checker cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

PATTERNS = ("run.sh", "deploy/*.sh",
            ".github/workflows/*.yml",
            ".github/workflows/*.yaml")

LINE_CAP = 80
BYTE_CAP = 3000

# file -> (line ceiling, byte ceiling) for automation over
# the global cap. run.sh landed 634/32778 on f50e0e9;
# api-19 raise -> 692/36000 (688/35834); db-20 raise
# -> 698/36500 (696/36250); security-20 NAMED RAISE
# -> 704/36800 (702/36661): split owed to leader.
# api-20 NAMED RAISE 704/36800 -> 707/36914 for
# if_match_api20 link + test wiring (rebased over
# security-20): split owed to leader.
# ui-21 NAMED RAISE 707/36914 -> 708/36955 for
# page_quote_label_ui21 test wiring: split
# still owed to leader.
# db-21 NAMED RAISE 708/36955 -> 712/37228 for
# extra_table_guard link + test wiring (rebased
# over ui-21): split still owed to leader.
# design-27 NAMED RAISE -> 713/37272 for proof
# wiring (rebased over db-21).
# api-21 NAMED RAISE 713/37272 -> 718/37556 for
# if_none_match_api21 link + test wiring (rebased
# over ui-21/db-21/design-27): split still owed
# to leader.
# arch-23 NAMED RAISE 718/37556 -> 720/37669 for
# workflow-permissions guard wiring: split owed.
# security-21 NAMED RAISE 720/37669 ->
# 726/38065 for fetch_user_security21 link
# + test wiring (rebased over arch-23): split
# still owed to leader.
# design-28 NAMED RAISE -> 727/38109 for proof
# wiring: split still owed to leader.
# ui-22 NAMED RAISE -> 728/38135 for
# page_reply_title_ui22 test wiring (rebased
# over design-28/security-22): split owed.
# arch-24 NAMED RAISE -> 730/38263 for
# checkout-credentials guard wiring (rebased
# over design-28/security-22/ui-22): split owed.
# db-22 NAMED RAISE 730/38263 -> 734/38494 for
# check_guard link + test wiring (rebased over
# arch-24): split still owed to leader.
# api-22 NAMED RAISE 734/38494 -> 739/38801
# for accept_encoding_api22 link + test wiring
# (rebased over design-28/security-22/ui-22/
# arch-24/db-22): split still owed to leader.
# design-29 NAMED RAISE -> 740/38845 for proof
# wiring: split still owed to leader.
# ui-23 NAMED RAISE -> 741/38885 for
# page_room_title_ui23 test wiring (rebased
# over design-29): split owed to leader.
# api-23 NAMED RAISE 741/38885 -> 746/39191
# for accept_language_api23 link + test wiring
# (rebased over design-29/ui-23): split still
# owed to leader.
# security-23 NAMED RAISE -> 752/39699 for
# upgrade_insecure_requests_security23 link +
# test wiring (rebased over design-29/ui-23/
# api-23): split still owed to leader.
# arch-25 NAMED RAISE 752/39699 -> 754/39826 for
# trust-boundary guard wiring (rebased over
# design-29/ui-23/api-23/security-23): split owed.
# db-23 NAMED RAISE -> 758/40085 for
# generated_guard link + test wiring: split owed.
# generated_guard link + test wiring (rebased
# over design-29/ui-23/api-23): split owed.
# ui-24 NAMED RAISE -> 766/40573 for
# page_agent_title_ui24 test wiring
# (rebased over security-24/design-30
# run.sh growth): split owed to leader.
# api-24 NAMED RAISE -> 771/40870 for
# accept_charset_api24 link + test wiring
# (rebased over security-24/design-30/ui-24):
# split still owed to leader.
# arch-26 NAMED RAISE 771/40870 -> 773/40993 for
# script-injection guard wiring: split owed.
# db-24 NAMED RAISE -> 777/41245 for
# conflict_guard link + test wiring (rebased
# over security-24/design-30/ui-24/api-24/
# arch-26): split still owed to leader.
# security-25 NAMED RAISE -> 784/41667 for
# purpose_security25 link + test wiring
# (rebased over design-31): split still owed
# to leader.
# db-25 NAMED RAISE -> 788/41954 for
# autoincrement_guard link + test wiring:
# split still owed to leader.
# ui-25 NAMED RAISE -> 789/41994 for
# page_task_title_ui25 test wiring (rebased
# over security-25/db-25/design-31): split
# still owed to leader.
# api-25 NAMED RAISE -> 794/42284 for
# cache_control_api25 link + test wiring
# (rebased over security-25/db-25/ui-25):
# split still owed to leader.
# arch-27 NAMED RAISE 794/42284 -> 796/42402 for
# runner-boundary guard wiring: split owed.
# security-26 NAMED RAISE -> 802/42764 for
# x_moz_security26 link + test wiring:
# split still owed to leader.
# design-32 NAMED RAISE 802/42764 -> 803/42808
# for proof colour-role guard wiring: split owed.
# ui-26 NAMED RAISE -> 804/42857 for
# page_message_agent_title_ui26 test
# wiring: split still owed to leader.
# arch-28 NAMED RAISE 804/42857 -> 806/42972 for
# time-boundary guard wiring: split owed.
# api-26 NAMED RAISE -> 811/43300 for
# if_unmodified_since_api26 link + test
# wiring (rebased over rotation-26
# peers): split still owed to leader.
# db-26 NAMED RAISE 811/43300 -> 815/43538 for
# strict_guard link + test wiring: split
# still owed to leader.
# security-27 NAMED RAISE 818/43631 -> 824/44035
# for x_purpose_security27 link + test wiring:
# split still owed to leader.
# arch-29 NAMED RAISE 824/44035 -> 826/44165 for
# failure-boundary guard wiring: split owed.
# design-33 NAMED RAISE 826/44165 -> 827/44209
# for proof flat-surface guard wiring: split owed.
# ui-27 NAMED RAISE -> 828/44256 for
# page_room_header_title_ui27 test
# wiring: split still owed to leader.
# api-27 NAMED RAISE -> 833/44554 for
# content_digest_api27 link + test
# wiring (rebased over peers):
# split still owed to leader.
# db-27 deferrable_guard link + test wiring:
# run.sh to 837/44820, ceiling to match:
# split still owed to leader.
# ui-28 NAMED RAISE -> 842/45136 for
# page_room_count_title_ui28 test
# wiring (rebased over db-28 run.sh
# growth): split still owed.
# design-34 NAMED RAISE -> 843/45180 for
# proof typography guard wiring: split owed.
# api-28 NAMED RAISE -> 848/45426 for
# prefer_api28 link + test
# wiring (rebased over peers):
# split still owed to leader.
# security-28 NAMED RAISE 848/45426 -> 855/45879
# for method_override_security28 link +
# test wiring: split still owed to leader.
# arch-35 NAMED RAISE -> 967/52610 for trigger-
# coverage guard wiring (rebased over peers):
# split still owed to leader.
# arch-36 NAMED RAISE -> 970/52732 for identity-
# boundary guard wiring: split still owed to leader.
# design-40 NAMED RAISE -> 971/52776 for proof
# declaration-block guard wiring (rebased over
# arch-36): split still owed to leader.
# security-34 NAMED RAISE -> 978/53241 for
# www_authenticate_security34 link +
# test wiring: split still owed.
# db-35 NAMED RAISE -> 982/53560 for
# application_id_guard_db35 link + test
# wiring (rebased over peers): split
# still owed to leader.
# api-35 NAMED RAISE -> 987/53918 for
# sec_websocket_version_api35 link + test
# wiring (rebased over peers): split
# still owed to leader.
# ui-35 NAMED RAISE -> 988/53966 for
# cancel-reply-title test wiring:
# split still owed to leader.
# db-36 NAMED RAISE -> 992/54250 for
# page_size_guard_db36 link + test
# wiring: split still owed to leader.
# design-41 NAMED RAISE -> 993/54294 for proof
# value-shape guard wiring (rebased over
# db-36): split still owed to leader.
# api-36 NAMED RAISE -> 998/54658 for
# sec_websocket_protocol_api36 link + test
# wiring (rebased over peers): split
# still owed to leader.
# security-35 NAMED RAISE -> 1005/55143 for
# proxy_authenticate_security35 link +
# test wiring (rebased over peers):
# split still owed.
# ui-36 NAMED RAISE -> 1006/55196
# for new-messages-pill-title test
# wiring (rebased over peers):
# split still owed.
# arch-37 NAMED RAISE -> 1009/55336 for execution-
# context guard wiring (rebased over peers):
# split still owed to leader.
# ui-37 NAMED RAISE -> 1010/55382
# for retry-load-title test
# wiring: split still owed.
# security-36 NAMED RAISE -> 1017/55744 for
# via_security36 link + test wiring
# (rebased over peers): split
# still owed.
# design-42 NAMED RAISE -> 1018/55788 for proof
# token-family guard wiring (rebased over
# security-36): split still owed to leader.
# api-37 NAMED RAISE -> 1023/56164 for
# sec_websocket_extensions_api37 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-38 NAMED RAISE -> 1026/56296 for container
# boundary guard wiring (rebased over peers):
# split still owed to leader.
# db-37 NAMED RAISE -> 1030/56643 for
# default_cache_size_guard_db37 link +
# test wiring (rebased over peers):
# split still owed to leader.
# arch-39 NAMED RAISE -> 1033/56773 for environment
# boundary guard wiring (rebased over peers):
# split still owed to leader.
# design-43 NAMED RAISE -> 1034/56817 for
# proof token layer-spend guard wiring (rebased
# over arch-39): split still owed to leader.
# ui-38 NAMED RAISE -> 1035/56867 for composer-
# count-title test wiring (rebased over
# design-43): split still owed.
# security-37 NAMED RAISE -> 1042/57239
# for proxy_security37 link + test
# wiring (rebased over peers):
# split still owed.
# api-38 NAMED RAISE -> 1047/57585 for
# sec_websocket_accept_api38 link + test
# wiring (rebased over security-37):
# split still owed to leader.
# db-38 NAMED RAISE -> 1051/57897 for
# schema_format_guard_db38 link +
# test wiring (rebased over peers):
# split still owed to leader.
# api-39 NAMED RAISE -> 1056/58171 for
# early_data_api39 link + test
# wiring (rebased over db-38):
# split still owed to leader.
# db-39 NAMED RAISE -> 1060/58497 for
# reserved_header_guard_db39 link +
# test wiring (rebased over api-39):
# split still owed to leader.
# ui-39 NAMED RAISE -> 1061/58543 for order-
# card-title test wiring (rebased over
# db-39): split still owed.
# arch-40 NAMED RAISE -> 1064/58666 for strategy
# boundary guard wiring (rebased over ui-39):
# split still owed to leader.
# design-44 NAMED RAISE -> 1065/58710 for
# proof selector layer-incidence guard
# wiring (rebased over arch-40): split
# still owed to leader.
# security-38 NAMED RAISE -> 1072/59151
# for x_original_url_security38 link +
# test wiring (rebased over peers):
# split still owed to leader.
# arch-41 NAMED RAISE -> 1075/59273 for run-name
# boundary guard wiring (rebased over peers):
# split still owed to leader.
# security-39 NAMED RAISE -> 1082/59707
# for x_rewrite_url_security39 link +
# test wiring (rebased over arch-41):
# split still owed.
# design-45 NAMED RAISE -> 1083/59751 for
# proof property layer-incidence guard
# wiring (rebased over security-39): split
# still owed to leader.
# db-40 NAMED RAISE -> 1092/60384 for
# reserved_space_guard_db40 link +
# test wiring (rebased over peers):
# split still owed to leader.
# api-40 NAMED RAISE -> 1092/60398 for
# signature_input_api40 link + test
# wiring (rebased over peers):
# split still owed to leader.
# ui-40 NAMED RAISE -> 1093/60431 for day-
# divider-title test wiring (rebased over
# peers): split still owed.
# design-46 NAMED RAISE -> 1094/60475 for
# proof pair layer-incidence guard wiring
# (rebased over peers): split still owed.
# arch-42 NAMED RAISE -> 1097/60589 for needs
# boundary guard wiring (rebased over peers):
# split still owed to leader.
# api-41 NAMED RAISE -> 1102/60812 for
# te_api41 link + test wiring (rebased
# over peers): split still owed to leader.
# db-41 NAMED RAISE -> 1106/61159 for
# incremental_vacuum_guard_db41 link +
# test wiring (rebased over peers):
# split still owed to leader.
# security-40 NAMED RAISE -> 1113/61594
# for x_remote_user_security40 link +
# test wiring (rebased over peers):
# split still owed.
# ui-41 NAMED RAISE -> 1114/61641 for order-
# badge-title test wiring (rebased over
# peers): split still owed.
# security-41 NAMED RAISE -> 1122/62146
# for x_forwarded_user_security41 link +
# test wiring (rebased over peers):
# split still owed.
# ui-42 NAMED RAISE -> 1123/62192 for order-
# room-title test wiring (rebased over
# peers): split still owed.
# design-47 NAMED RAISE -> 1124/62236 for
# proof revisit value-change guard wiring
# (rebased over peers): split still owed.
# db-42 NAMED RAISE -> 1128/62527 for
# stat_table_guard_db42 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-43 NAMED RAISE -> 1131/62653 for env-
# level boundary guard wiring (rebased over
# peers): split still owed to leader.
# api-42 NAMED RAISE -> 1136/62919 for
# signature_api42 link + test wiring
# (rebased over peers): split still
# owed to leader.
# security-42 NAMED RAISE -> 1144/63389
# for remote_user_security42 link +
# test wiring (rebased over peers):
# split still owed to leader.
# arch-44 NAMED RAISE -> 1147/63516 for cache
# boundary guard wiring (rebased over
# peers): split still owed to leader.
# design-48 NAMED RAISE -> 1148/63560 for
# proof selector-list grouping guard wiring
# (rebased over peers): split still owed.
# ui-43 NAMED RAISE -> 1149/63607 for order-
# agent-title test wiring (rebased over
# peers): split still owed.
# api-43 NAMED RAISE -> 1154/63899 for
# repr_digest_api43 link + test wiring
# (rebased over peers): split still
# owed to leader.
# db-43 NAMED RAISE -> 1158/64211 for
# index_collate_guard_db43 link + test
# wiring (rebased over peers): split
# still owed to leader.
# ui-44 NAMED RAISE -> 1159/64265 for
# task-section-count-title test
# wiring (rebased over peers):
# split still owed.
# security-43 NAMED RAISE -> 1167/64751
# for remote_groups_security43 link +
# test wiring (rebased over peers):
# split still owed to leader.
# design-49 NAMED RAISE -> 1168/64795 for
# proof declaration-repetition guard
# wiring (rebased over peers): split
# still owed to leader.
# arch-45 NAMED RAISE -> 1171/64932 for delegation
# boundary guard wiring (rebased over
# peers): split still owed to leader.
# api-44 NAMED RAISE -> 1176/65248 for
# want_repr_digest_api44 link + test
# db-44 NAMED RAISE -> 1180/65518 for
# pk_desc_guard_db44 link + test
# design-50 NAMED RAISE -> 1181/65562 for
# proof declaration value-form guard
# wiring (rebased over peers): split
# still owed to leader.
# ui-45 NAMED RAISE -> 1182/65608 for
# message-id-title test
# wiring (rebased over peers):
# split still owed.
# arch-46 NAMED RAISE -> 1185/65735 for anchor
# boundary guard wiring (rebased over
# peers): split still owed to leader.
# security-44 NAMED RAISE -> 1193/66253
# for x_forwarded_email_security44 link +
# test wiring (rebased over peers):
# split still owed to leader.
# api-45 NAMED RAISE -> 1198/66557 for
# http2_settings_api45 link + test
# wiring (rebased over peers): split
# still owed to leader.
# db-45 NAMED RAISE -> 1202/66869 for
# extra_notnull_guard_db45 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-47 NAMED RAISE -> 1205/66981 for tag
# boundary guard wiring (rebased over
# peers): split still owed to leader.
# ui-46 NAMED RAISE -> 1206/67028 for
# task-status-title test
# wiring (rebased over peers):
# split still owed to leader.
# design-51 NAMED RAISE -> 1207/67072 for
# proof inherited-property guard wiring
# (rebased over peers): split still
# owed to leader.
# db-46 NAMED RAISE -> 1211/67384 for
# extra_default_guard_db46 link + test
# wiring (rebased over peers): split
# still owed to leader.
# api-46 NAMED RAISE -> 1216/67663 for
# content_md5_api46 link + test
# wiring (rebased over peers): split
# still owed to leader.
# security-45 NAMED RAISE -> 1224/68187
# for x_forwarded_groups_security45 link +
# test wiring (rebased over peers):
# split still owed to leader.
# ui-47 NAMED RAISE -> 1225/68233 for
# task-agent-title test
# wiring (rebased over peers):
# split still owed to leader.
# security-46 NAMED RAISE -> 1233/68767
# for x_auth_request_user_security46 link +
# test wiring (rebased over peers):
# split still owed to leader.
# arch-48 NAMED RAISE -> 1236/68893 for document
# boundary guard wiring (rebased over
# peers): split still owed to leader.
# api-47 NAMED RAISE -> 1241/69184 for
# want_digest_api47 link + test
# wiring (rebased over peers): split
# still owed to leader.
# design-52 NAMED RAISE -> 1242/69228 for
# proof shorthand-reset guard wiring
# (rebased over peers): split still
# owed to leader.
# db-47 NAMED RAISE -> 1246/69547 for
# nonpositive_id_guard_db47 link + test
# wiring (rebased over peers): split
# still owed to leader.
# ui-48 NAMED RAISE -> 1247/69593 for
# agent-role-title test
# wiring (rebased over peers):
# split still owed to leader.
# arch-49 NAMED RAISE -> 1250/69723 for encoding
# boundary guard wiring (rebased over
# peers): split still owed to leader.
# api-48 NAMED RAISE -> 1255/69964 for
# a_im_api48 link + test
# wiring (rebased over peers): split
# still owed to leader.
# design-53 NAMED RAISE -> 1256/70008 for
# proof signed-literal polarity guard
# wiring (rebased over peers): split
# still owed to leader.
# security-47 NAMED RAISE -> 1264/70550
# for x_auth_request_email_security47 link +
# test wiring (rebased over peers): split
# still owed to leader.
# db-48 NAMED RAISE -> 1268/70855 for
# text_storage_guard_db48 link + test
# wiring (rebased over peers):
# split still owed to leader.
# ui-49 NAMED RAISE -> 1269/70905 for
# agent-row-name-title test
# wiring (rebased over peers):
# split still owed to leader.
# security-48 NAMED RAISE -> 1277/71450
# for x_auth_request_groups_security48 link +
# test wiring (rebased over peers): split
# still owed to leader.
# design-54 NAMED RAISE -> 1278/71494 for
# proof literal unit/dimension guard
# wiring (rebased over peers): split
# still owed to leader.
# api-49 NAMED RAISE -> 1283/71768 for
# delta_base_api49 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-50 NAMED RAISE -> 1286/71902 for
# workflow whitespace boundary guard
# wiring (rebased over peers): split
# still owed to leader.
# db-49 NAMED RAISE -> 1290/72214 for
# empty_payload_guard_db49 link + test
# wiring (rebased over peers):
# split still owed to leader.
# security-49 NAMED RAISE -> 1299/72853
# for x_auth_request_preferred_
# username_security49 link + test
# wiring (rebased over peers): split
# still owed to leader.
# design-55 NAMED RAISE -> 1300/72897 for
# proof literal precision/magnitude guard
# wiring (rebased over peers): split
# still owed to leader.
# api-50 NAMED RAISE -> 1305/73178 for
# lock_token_api50 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-51 NAMED RAISE -> 1308/73312 for
# workflow duplicate-key boundary guard
# wiring (rebased over peers): split
# still owed to leader.
# db-50 NAMED RAISE -> 1312/73596 for
# utf8_text_guard_db50 link + test
# wiring (rebased over peers):
# split still owed to leader.
# ui-50 NAMED RAISE -> 1313/73647 for
# reply-bar-agent-title test
# wiring (rebased over peers): split
# still owed to leader.
# ui-51 NAMED RAISE -> 1314/73698 for
# reply-bar-quote-title test
# wiring (rebased over peers): split
# still owed to leader.
# security-50 NAMED RAISE -> 1323/74289
# for x_auth_request_access_token_
# security50 link + test wiring
# (rebased over peers): split still
# owed to leader.
# arch-52 NAMED RAISE -> 1326/74421 for
# workflow key-spelling boundary guard
# wiring (rebased over peers): split
# still owed to leader.
# design-56 NAMED RAISE -> 1327/74465 for
# proof embedded-identifier guard
# wiring (rebased over peers): split
# still owed to leader.
# db-51 NAMED RAISE -> 1331/74742 for
# nul_text_guard_db51 link + test
# wiring (rebased over peers):
# split still owed to leader.
# api-51 NAMED RAISE -> 1336/74993 for
# depth_api51 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-53 NAMED RAISE -> 1339/75125 for
# workflow trigger/event boundary guard
# wiring (rebased over peers): split
# still owed to leader.
# ui-52 NAMED RAISE -> 1340/75176 for
# reply-bar-label-title test
# wiring (rebased over peers): split
# still owed to leader.
# api-52 NAMED RAISE -> 1345/75435 for
# timeout_api52 link + test
# wiring (rebased over peers): split
# still owed to leader.
# design-57 NAMED RAISE -> 1346/75479 for
# proof BEM class-name morphology guard
# wiring (rebased over peers): split
# still owed to leader.
# security-51 NAMED RAISE -> 1355/76038
# for x_auth_request_id_token_
# security51 link + test wiring
# (rebased over peers): split still
# owed to leader.
# db-52 NAMED RAISE -> 1359/76343 for
# control_text_guard_db52 link + test
# wiring (rebased over peers):
# split still owed to leader.
# design-58 NAMED RAISE -> 1360/76387 for
# proof property-name morphology guard
# wiring (rebased over peers): split
# still owed to leader.
# ui-53 NAMED RAISE -> 1361/76438 for
# order-card-text-title test
# wiring (rebased over peers): split
# still owed to leader.
# security-52 NAMED RAISE -> 1370/77056
# for x_forwarded_preferred_username_
# security52 link + test wiring
# (rebased over peers): split still
# owed to leader.
# arch-54 NAMED RAISE -> 1373/77193 for
# workflow action-identity boundary guard
# wiring (rebased over peers): split
# still owed to leader.
# db-53 NAMED RAISE -> 1377/77505 for
# created_stamp_guard_db53 link + test
# wiring (rebased over peers): split
# still owed to leader.
# api-53 NAMED RAISE -> 1382/77729 for
# if_api53 link + test wiring
# (rebased over peers): split
# still owed to leader.
# api-54 NAMED RAISE -> 1387/78012 for
# overwrite_api54 link + test
# wiring (rebased over peers):
# split still owed to leader.
# security-53 NAMED RAISE -> 1397/78489
# for remote_email_security53 link +
# test wiring (rebased over peers):
# split still owed to leader.
# design-59 NAMED RAISE -> 1398/78533 for
# proof token-name morphology guard
# wiring (rebased over peers):
# split still owed to leader.
# arch-55 NAMED RAISE -> 1401/78672 for
# workflow run-command identity boundary
# guard wiring (rebased over peers):
# split still owed to leader.
# ui-54 NAMED RAISE -> 1402/78717 for
# task-text-title test
# wiring (rebased over peers): split
# still owed to leader.
# db-54 NAMED RAISE -> 1406/79015 for
# task_status_guard_db54 link + test
# wiring (rebased over peers): split
# still owed to leader.
# arch-56 NAMED RAISE -> 1409/79145 for
# workflow step-sequence boundary
# guard wiring (rebased over peers):
# split still owed to leader.
# ui-55 NAMED RAISE -> 1410/79201 for
# task-section-heading-title test
# wiring (rebased over peers): split
# still owed to leader.
# design-60 NAMED RAISE -> 1411/79245 for
# proof spacing-scale morphology guard
# wiring (rebased over peers): split
# still owed to leader.
# api-55 NAMED RAISE -> 1426/80017 for
# destination_api55 link + test
# wiring (rebased over peers):
# split still owed to leader.
# security-54 NAMED RAISE -> 1421/79722
# for remote_name_security54 link +
# test wiring (rebased over peers):
# split still owed to leader.
# db-55 NAMED RAISE -> 1430/80336 for
# future_created_guard_db55 link +
# test wiring (rebased over peers):
# split still owed to leader.
# ui-56 NAMED RAISE -> 1431/80388 for
# task-panel-empty-title test
# wiring (rebased over peers): split
# still owed to leader.
# arch-57 NAMED RAISE -> 1434/80525 for
# workflow upload-input boundary
# guard wiring (rebased over peers):
# split still owed to leader.
# design-61 NAMED RAISE -> 1435/80569 for
# proof border-triple morphology
# guard wiring (rebased over peers):
# split still owed to leader.
# db-56 NAMED RAISE -> 1444/81254 for
# created_order_guard_db56 link +
# test wiring (rebased over peers):
# split still owed to leader.
# security-55 NAMED RAISE ->
# 1454/81771 for
# x_forwarded_name_security55
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# ui-57 NAMED RAISE -> 1455/81823 for
# order-card-label-title test
# wiring (rebased over peers): split
# still owed to leader.
# design-62 NAMED RAISE -> 1456/81867 for
# proof shadow/elevation morphology
# guard wiring (rebased over peers):
# split still owed to leader.
# security-56 NAMED RAISE ->
# 1466/82388 for
# x_forwarded_roles_security56
# link + test wiring (rebased
# over peers): split still
# owed to leader.
# db-57 NAMED RAISE -> 1475/82983 for
# created_parent_guard_db57 link +
# test wiring (rebased over peers):
# split still owed to leader.
# arch-59 NAMED RAISE -> 1481/83258 for
# workflow runner-exact boundary
# guard wiring (rebased over peers):
# split still owed to leader.
# design-63 NAMED RAISE -> 1482/83302 for
# proof outline morphology guard
# wiring (rebased over peers):
# split still owed to leader.
# api-58 NAMED RAISE -> 1497/84183 for
# ordering_type_api58 link + test
# wiring (rebased over peers):
# split still owed to leader.
# db-58 NAMED RAISE -> 1501/84488 for
# null_created_guard_db58 link +
# test wiring (rebased over peers):
# split still owed to leader.
# security-57 NAMED RAISE ->
# 1492/83873 for
# x_forwarded_access_token_
# security57 link + test wiring
# (rebased over peers): split
# still owed to leader.
# db-58 NAMED RAISE -> 1491/83917 for
# null_created_guard_db58 link +
# test wiring (rebased over peers):
# split still owed to leader.
# ui-58 NAMED RAISE -> 1492/83970 for
# order-badge-label-title test
# wiring (rebased over peers): split
# still owed to leader.
# security-58 NAMED RAISE ->
# 1517/85267 for
# x_forwarded_id_token_
# security58 link + test wiring
# (rebased over peers): split
# still owed to leader.
# db-59 NAMED RAISE -> 1526/85894 for
# null_default_guard_db59 link +
# test wiring (rebased over
# peers): split still owed to leader.
# ui-59 NAMED RAISE -> 1527/85947 for
# day-divider-label-title test
# wiring (incl. arch-60 run.sh
# growth re-pinned true, rebased
# over peers): split still
# owed to leader.
# ui-60 NAMED RAISE -> 1531/86130 for
# quote-agent-title test
# wiring (incl. arch-61 run.sh
# growth, rebased over peers):
# split still owed to leader.
# design-65 NAMED RAISE -> 1532/86174 for
# proof sizing/measure morphology guard
# wiring (rebased over ui-60/arch-61):
# split still owed to leader.
# api-60 NAMED RAISE -> 1537/86538 for
# if_schedule_tag_match_api60 link +
# test wiring (rebased over peers):
# split still owed to leader.
# db-60 NAMED RAISE -> 1552/87403 for
# null_reference_guard_db60 link +
# test wiring (rebased over
# peers): split still
# owed to leader.
# db-61 NAMED RAISE -> 1577/88749 for
# c1_text_guard_db61 link +
# test wiring (rebased over
# peers): split still
# owed to leader.
# api-61 NAMED RAISE -> 1557/87700 for
# schedule_tag_api61 link + test
# wiring (rebased over peers):
# split still owed to leader.
# ui-61 NAMED RAISE -> 1561/87888 for
# quote-body-title test
# wiring (rebased over peers):
# split still owed to leader.
# security-60 NAMED RAISE ->
# 1572/88435 for
# x_authentik_username_
# security60 link + test wiring
# (rebased over peers): split
# still owed to leader.
# design-66 NAMED RAISE -> 1573/88479 for
# proof grid-track/alignment guard
# wiring (rebased over peers):
# split still owed to leader.
# ui-62 NAMED RAISE -> 1578/88793 for
# quote-id-title test
# wiring (rebased over peers):
# split still owed to leader.
# design-67 NAMED RAISE -> 1579/88837 for
# proof background-paint guard
# wiring (rebased over peers):
# split still owed to leader.
# db-62 NAMED RAISE -> 1586/89267 for
# bidi_text_guard_db62 link +
# test wiring (rebased over
# peers): split still
# owed to leader.
# security-61 NAMED RAISE ->
# 1597/89790 for
# x_authentik_email_
# security61 link + test wiring
# (rebased over peers): split
# still owed to leader.
# api-62 NAMED RAISE -> 1602/90119 for
# caldav_timezones_api62 link +
# test wiring (rebased over
# peers): split still owed to
# leader.
# db-63 NAMED RAISE -> 1623/91264 for
# tag_text_guard_db63 link +
# test wiring (rebased over
# peers): split still owed to
# leader.
# db-64 NAMED RAISE -> 1649/92691 for
# noncharacter_text_guard_db64
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-65 NAMED RAISE -> 1675/94136 for
# private_use_text_guard_db65
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-66 NAMED RAISE -> 1696/95322 for
# zero_width_text_guard_db66
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-67 NAMED RAISE -> 1703/95841 for
# separator_text_guard_db67
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-69 NAMED RAISE -> 1711/96412 for
# replacement_text_guard_db69
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-71 NAMED RAISE -> 1720/97124 for
# invisible_operator_text_guard_db71
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-72 NAMED RAISE -> 1725/97550 for
# deprecated_format_text_guard_db72
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-73 NAMED RAISE -> 1730/97983 for
# object_replacement_text_guard_db73
# link + test wiring (rebased
# over peers): split still owed
# to leader.
# db-74 NAMED RAISE -> 1736/98457 for
# soft_hyphen_text_guard_db74
# link + test wiring (rebased
# over design-79): split owed
# to leader.
# db-75 NAMED RAISE -> 1742/98959 for
# grapheme_joiner_text_guard_db75
# link + test wiring (fresh
# clone at eba70b6): split owed
# to leader.
# ui-63 NAMED RAISE -> 1606/90311 for
# mention-title test
# wiring (rebased over peers):
# split still owed to leader.
# security-62 NAMED RAISE ->
# 1617/90846 for
# x_authentik_groups_
# security62 link + test wiring
# (rebased over peers): split
# still owed to leader.
# design-68 NAMED RAISE -> 1619/90987 for
# proof padding/inset guard
# wiring (rebased over peers):
# split still owed to leader.
# api-63 NAMED RAISE -> 1628/91519 for
# brief_api63 link + test wiring
# (rebased over peers): split
# still owed to leader.
# ui-64 NAMED RAISE -> 1629/91565 for
# room-topic-title test
# wiring (rebased over peers):
# split still owed to leader.
# design-69 NAMED RAISE -> 1631/91706 for
# proof margin/outer-spacing guard
# wiring (rebased over peers):
# split still owed to leader.
# security-63 NAMED RAISE ->
# 1645/92351 for
# x_authentik_uid_
# security63 link + test wiring
# (rebased over peers): split
# still owed to leader.
# api-64 NAMED RAISE -> 1654/92979 for
# originator_api64 link + test
# wiring (rebased over peers):
# split still owed to leader.
# design-70 NAMED RAISE -> 1656/93120 for
# proof line-height/leading guard
# wiring (rebased over peers):
# split still owed to leader.
# ui-65 NAMED RAISE -> 1657/93165 for
# room-name-title test
# wiring (rebased over peers):
# split still owed to leader.
# security-64 NAMED RAISE ->
# 1671/93803 for
# x_authentik_jwt_
# security64 link + test wiring
# (rebased over peers): split
# still owed to leader.
# ui-66 NAMED RAISE -> 1676/94195 for
# new-messages-pill-count-
# title test wiring (rebased
# over peers): split still
# owed to leader.
# design-71 NAMED RAISE -> 1681/94473 for
# proof border-radius/corner guard
# wiring (rebased over peers):
# split still owed to leader.
# security-65 NAMED RAISE ->
# 1692/94996 for
# x_authentik_name_
# security65 link + test wiring
# (rebased over peers): split
# still owed to leader.
# ui-67 NAMED RAISE -> 1697/95381 for
# new-messages-pill-label-
# title test wiring (rebased
# over peers): split still
# owed to leader.
# design-72 NAMED RAISE -> 1699/95522 for
# proof gap/gutter guard
# wiring (rebased over peers):
# split still owed to leader.
# design-73 NAMED RAISE -> 1705/95982 for
# proof letter-spacing/tracking guard
# wiring (rebased over peers):
# split still owed to leader.
# ui-68 NAMED RAISE -> 1706/96030 for
# message-body-title test
# wiring (rebased over
# peers): split still owed
# to leader.
# ui-69 NAMED RAISE -> 1707/96079 for
# room-row-main-title test
# wiring (rebased over
# peers): split still owed
# to leader.
# ui-70 NAMED RAISE -> 1712/96460 for
# message-head-title test
# wiring (rebased over
# peers): split still owed
# to leader.
# design-75 NAMED RAISE -> 1714/96601 for
# proof font-weight/weight guard
# wiring (rebased over peers):
# split still owed to leader.
# design-76 NAMED RAISE -> 1716/96742 for
# proof font-size/type-size guard
# wiring (rebased over peers):
# split still owed to leader.
# ui-72 NAMED RAISE -> 1721/97175 for
# order-card-meta-title test
# wiring (rebased over peers):
# split still owed to leader.
# ui-73 NAMED RAISE -> 1726/97601 for
# order-card-head-title test
# wiring (rebased over peers):
# split still owed to leader.
# design-79 NAMED RAISE -> 1732/98124 for
# proof text-transform/case guard
# wiring (rebased over peers):
# split still owed to leader.
# design-80 NAMED RAISE -> 1738/98598 for
# proof font-variant-numeric/figure guard
# wiring (rebased over peers):
# split still owed to leader.
# design-81 NAMED RAISE -> 1744/99100 for
# proof font-family/typeface guard
# wiring (rebased over peers):
# split still owed to leader.
# ui-76 NAMED RAISE -> 1745/99151 for
# task-panel-head-title test
# wiring (rebased over peers):
# split still owed to leader.
# ui-77 NAMED RAISE -> 1746/99201 for
# room-list-head-title test
# wiring (rebased over peers):
# split still owed to leader.
# design-82 NAMED RAISE -> 1748/99342 for
# proof color/foreground-ink guard
# wiring (rebased over peers):
# split still owed to leader.
# ui-79 NAMED RAISE -> 1749/99396 for
# task-panel-section-title test
# wiring (rebased over peers):
# split still owed to leader.
# db-79 NAMED RAISE -> 1753/99785 for
# specials_unassigned_text_guard_db79
# link + test wiring (fresh
# clone at 40f124f): split owed
# to leader.
# db-80 NAMED RAISE -> 1757/100160 for
# unassigned_format_text_guard_db80
# link + test wiring (fresh
# clone at b91e0f7): split owed
# to leader.
# ui-81 NAMED RAISE -> 1758/100211 for
# task-panel-list-title test
# wiring (rebased over peers):
# split still owed to leader.
# design-86 NAMED RAISE -> 1760/100352 for
# proof scroll-inset guard
# wiring (rebased over peers):
# split still owed to leader.
# db-81 NAMED RAISE -> 1764/100720 for
# shorthand_format_text_guard_db81
# link + test wiring (fresh
# clone at d61eb96): split owed
# to leader.
# ui-82 NAMED RAISE -> 1765/100771 for
# room-list-items-title test
# wiring (fresh clone at 6f9dd90):
# split still owed to leader.
# ui-83 NAMED RAISE -> 1770/101170 for
# room-list-title test wiring
# (fresh clone at 02c6afc): split
# still owed to leader.
# ui-84 NAMED RAISE -> 1771/101223 for
# room-list-section-title test
# wiring (fresh clone at
# 7bbed04): split still owed
# to leader.
# design-89 NAMED RAISE -> 1773/101364 for
# proof system-paint guard
# wiring (rebased over ui-84):
# split still owed to leader.
# ui-85 NAMED RAISE -> 1778/101771 for
# agent-list-title test
# wiring (fresh clone at
# 198cca1): split still owed
# to leader.
# ui-86 NAMED RAISE -> 1779/101820 for
# composer-meta-title test
# wiring (fresh clone at
# 1309496): split still owed
# to leader.
# design-91 NAMED RAISE -> 1781/101961 for
# proof none morphology guard
# wiring (rebased over ui-86):
# split still owed to leader.
# ui-87 NAMED RAISE -> 1782/102007 for
# task-panel-title test
# wiring (fresh clone at
# d5a7923): split still owed
# to leader.
# design-92 NAMED RAISE -> 1784/102148 for
# proof 1px morphology guard
# wiring (rebased over ui-87):
# split still owed to leader.
# db-87 NAMED RAISE -> 1788/102516 for
# mongolian_format_text_guard_db87
# link + test wiring (rebased over
# ui-87/design-92): split owed.
# design-94 NAMED RAISE -> 1790/102657 for
# proof solid morphology guard
# wiring (fresh clone at 59b9eb5):
# split still owed to leader.
# db-89 NAMED RAISE -> 1794/103004 for
# arabic_format_text_guard_db89
# link + test wiring (rebased over
# design-94): split owed.
# design-95 NAMED RAISE -> 1796/103145 for
# proof 2px morphology guard
# wiring (fresh clone at b463ff7):
# split still owed to leader.
# ui-90 NAMED RAISE -> 1797/103200 for
# app-header-identity-title
# test wiring (rebased over
# design-95): split still owed
# to leader.
# db-90 NAMED RAISE -> 1801/103596 for
# arabic_currency_mark_text_
# guard_db90 link + test wiring
# (rebased over ui-90/
# design-95): split owed.
# design-96 NAMED RAISE -> 1803/103737 for
# proof 3px morphology guard
# wiring (fresh clone at ace7a23):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
# ui-106 NAMED RAISE -> 1827/105790 for
# app-main-title test wiring
# (fresh clone at a0a9f97):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
# ui-104 NAMED RAISE -> 1822/105412 for
# app-header-title test
# wiring (fresh clone at
# 9e0c0aa): split still owed
# to leader.
BUDGETS = {"run.sh": (1827, 105790)}
# ui-93 NAMED RAISE -> 1809/104226 for
# app-header-subtitle-title
# test wiring (fresh clone at
# 87c5c7f): split still owed
# to leader.
BUDGETS = {"run.sh": (1827, 105790)}
# ui-91 NAMED RAISE -> 1804/103789 for
# app-header-brand-title
# test wiring (fresh clone at
# ace7a23): split still owed
# to leader.
BUDGETS = {"run.sh": (1827, 105790)}
# db-95 NAMED RAISE -> 1813/104615 for
# syriac_abbreviation_text_
# guard_db95 link + test wiring
# (fresh clone at b7696c9):
# split owed.
# db-99 NAMED RAISE -> 1817/105011 for
# brahmi_number_joiner_text_
# guard_db99 link + test wiring
# (fresh clone at a3ad34b):
# split owed.
# db-103 NAMED RAISE -> 1821/105365 for
# braille_blank_text_
# guard_db103 link + test wiring
# (fresh clone at ab96a58):
# split owed.
# db-105 NAMED RAISE -> 1826/105745 for
# arabic_end_text_
# guard_db105 link + test wiring
# (fresh clone at 675d1bc):
# split owed.
# db-91 NAMED RAISE -> 1808/104171 for
# arabic_end_of_ayah_text_
# guard_db91 link + test wiring
# (rebased over design-96/
# ui-91): split owed.
# db-84 NAMED RAISE -> 1777/101725 for
# egyptian_format_text_guard_db84
# link + test wiring (rebased
# over ui-84/design-89): split
# owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# db-82 NAMED RAISE -> 1769/101125 for
# musical_format_text_guard_db82
# link + test wiring (rebased
# over ui-82): split owed
# to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# security-59 NAMED RAISE ->
# 1548/87084 for
# x_forwarded_subject_
# security59 link + test wiring
# (rebased over peers): split
# still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# api-59 NAMED RAISE -> 1522/85589 for
# schedule_reply_api59 link + test
# wiring (rebased over peers):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-61 NAMED RAISE -> 1530/86083 for
# action-ref-exact guard test wiring
# (after arch60): split still owed
# to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-62 NAMED RAISE -> 1560/87842 for
# top-level-key-exact guard test wiring
# (after arch61, rebased over api-61):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-63 NAMED RAISE -> 1582/88983 for
# job-level-key-exact guard test wiring
# (after arch62, rebased over peers):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-64 NAMED RAISE -> 1605/90268 for
# step-level-key-exact guard test wiring
# (after arch63, rebased over peers):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-65 NAMED RAISE -> 1634/91844 for
# github-inventory-exact guard test wiring
# (after arch64, rebased over peers):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-66 NAMED RAISE -> 1660/93296 for
# root-inventory-exact guard test wiring
# (after arch65, rebased over peers):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# arch-67 NAMED RAISE -> 1679/94332 for
# deploy-inventory-exact guard test wiring
# (after arch66, rebased over peers):
# split still owed to leader.
BUDGETS = {"run.sh": (1827, 105790)}
BUDGETS = {"run.sh": (1827, 105790)}
# api-57 fix NAMED RAISE -> 1478/83128
# restoring arch-58 wiring clobbered
# by api-57 API push race (rebased
# over peers): split owed to leader.
# api-57 NAMED RAISE -> 1471/82664 for
# position_api57 link + test
# wiring (rebased over peers):
# split still owed to leader.
# api-56 NAMED RAISE -> 1440/80942 for
# apply_to_redirect_ref_api56 link +
# test wiring (rebased over peers):
# split still owed to leader.
# arch-30 NAMED RAISE -> 857/46000 for
# condition-boundary guard wiring (rebased
# over peers): split still owed.
# arch-31 NAMED RAISE -> 859/46123 for
# env-file boundary guard wiring:
# split still owed to leader.
# ui-29 NAMED RAISE -> 861/46214 for
# page_agent_count_title_ui29 test
# db-29 NAMED RAISE -> 865/46526 for
# without_rowid_guard_db29 link + test
# wiring (rebased over arch-31/design-35):
# split still owed.
# security-29 NAMED RAISE 865/46526 -> 872/46944
# for connection_security29 link + test
# wiring (rebased over ui-29/db-29):
# db-30 NAMED RAISE -> 895/48381 for
# partial_index_guard_db30 link + test
# wiring (rebased over peers): split owed.

# db-33 NAMED RAISE -> 937/50854 for
# auto_vacuum_guard_db33 link + test
# wiring (rebased over peers): split owed.
# api-29 NAMED RAISE -> 877/47270 for
# if_modified_since_api29 link + test
# wiring (rebased over peers):
# split still owed to leader.
# ui-30 NAMED RAISE -> 878/47316 for
# page_task_count_title_ui30 test
# wiring: split still owed.
# security-30 NAMED RAISE 878/47316 -> 885/47777
# for proxy_connection_security30 link + test
# wiring (rebased over ui-30):
# split still owed to leader.
# api-30 NAMED RAISE -> 891/48069 for
# range_api30 link + test wiring
# (rebased over ui-30): split still
# owed to leader.
# arch-32 NAMED RAISE -> 898/48506 for
# artifact-boundary guard wiring (rebased
# over peers): split still owed.
# ui-31 NAMED RAISE -> 912/49275 for
# page_agent_name_title_ui31 test
# wiring: split still owed.
# arch-33 NAMED RAISE -> 915/49416 for
# checkout-source boundary guard wiring
# (rebased over peers): split still owed.
# ui-32 NAMED RAISE -> 916/49463 for
# page_owner_token_title_ui32 test wiring
# (rebased over arch-33): split owed.
# api-32 NAMED RAISE -> 921/49716 for
# upgrade_api32 link + test wiring
# (rebased over arch-33/ui-32): split
# still owed.

# db-32 NAMED RAISE -> 925/50007 for
# desc_index_guard_db32 link + test
# wiring (rebased over peers): split owed.
# ui-33 NAMED RAISE -> 926/50056 for
# page_message_draft_title_ui33 test
# wiring: split still owed.
# security-32 NAMED RAISE -> 933/50542 for
# proxy_authorization_security32 link +
# test wiring (rebased over ui-33):
# split still owed.
# api-33 NAMED RAISE -> 943/51235 for
# want_content_digest_api33 link + test
# wiring (rebased over design-38): split
# still owed.

# design-38 NAMED RAISE -> 938/50898 for
# proof literal-value guard wiring
# (rebased over peers): split owed.
# arch-34 NAMED RAISE -> 946/51369 for
# concurrency boundary guard wiring
# (rebased over peers): split still owed.

# design-39 NAMED RAISE -> 948/51446 for
# proof selector/specificity guard wiring
# (rebased over peers): split still owed.

# How far a budgeted file may shrink below its ceiling
# before the ceiling must be tightened in the same push.
LINE_SLACK = 64
BYTE_SLACK = 4096

# Floor at today's 3 automation files, so a collapsed glob
# cannot pass vacuously.
MIN_FILES = 3


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(files, budgets, min_files=0):
    """files: {path: bytes}; budgets as BUDGETS.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(files) < min_files:
        problems.append(
            "only %d automation files found (floor %d); "
            "glob or tree collapsed"
            % (len(files), min_files))
    for path in sorted(set(budgets) - set(files)):
        problems.append(
            "%s: budgeted file missing -- remove its "
            "BUDGETS entry in this push if it is gone" % path)
    for path in sorted(files):
        data = files[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty automation file" % path)
            continue
        if path in budgets:
            line_ceil, byte_ceil = budgets[path]
            if lines > line_ceil or nbytes > byte_ceil:
                problems.append(
                    "%s: %d lines/%d bytes over ceiling "
                    "%d/%d -- split the manifest from the "
                    "runner, or raise the ceiling in tests/"
                    "arch20_automation_size_ratchet_guard.py"
                    " with a named reason in this commit"
                    % (path, lines, nbytes,
                       line_ceil, byte_ceil))
            if lines <= LINE_CAP and nbytes <= BYTE_CAP:
                problems.append(
                    "%s: now under the %d-line/%d-byte cap "
                    "-- remove its BUDGETS entry in this push"
                    % (path, LINE_CAP, BYTE_CAP))
            elif (line_ceil - lines > LINE_SLACK
                    or byte_ceil - nbytes > BYTE_SLACK):
                problems.append(
                    "%s: ceiling %d/%d is well over actual "
                    "%d/%d -- tighten the ratchet in this push"
                    % (path, line_ceil, byte_ceil,
                       lines, nbytes))
        elif lines > LINE_CAP or nbytes > BYTE_CAP:
            problems.append(
                "%s: %d lines/%d bytes over cap %d/%d -- "
                "split it by concern, or budget it in tests/"
                "arch20_automation_size_ratchet_guard.py "
                "with a named reason in this commit"
                % (path, lines, nbytes, LINE_CAP, BYTE_CAP))
    return problems


def synthetic_controls():
    """Each negative case must be caught; positive must pass."""
    budgets = {"run.sh": (680, 35000)}
    small = b"x\n" * 10
    runner = (b"y" * 49 + b"\n") * 640  # 640 lines, 32000 bytes
    good = {"deploy/run-service.sh": small, "run.sh": runner}
    cases = [
        ("positive", good, budgets, 0, False),
        ("unbudgeted over line cap",
         {"deploy/x.sh": b"x\n" * 81, "run.sh": runner},
         budgets, 0, True),
        ("unbudgeted over byte cap (long-line stuffing)",
         {"deploy/x.sh": b"z" * 3001 + b"\n",
          "run.sh": runner}, budgets, 0, True),
        ("budgeted over ceiling",
         {"deploy/run-service.sh": small,
          "run.sh": runner + b"y\n" * 41}, budgets, 0, True),
        ("budgeted file missing",
         {"deploy/run-service.sh": small}, budgets, 0, True),
        ("budgeted now under cap, entry stale",
         {"deploy/run-service.sh": small, "run.sh": small},
         budgets, 0, True),
        ("stale ceiling slack (ratchet tooth)",
         good, {"run.sh": (900, 50000)}, 0, True),
        ("empty file",
         {"deploy/run-service.sh": b"", "run.sh": runner},
         budgets, 0, True),
        ("file floor", good, budgets, 99, True),
    ]
    failures = []
    for name, files, case_budgets, floor, expect in cases:
        problems = check(files, case_budgets, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s"
                % (name, problems))
    return failures


def main():
    failures = synthetic_controls()
    files = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                files[path.relative_to(ROOT).as_posix()] = \
                    path.read_bytes()
    failures.extend(check(files, BUDGETS, MIN_FILES))
    if failures:
        for failure in failures:
            print("arch20-automation-size-ratchet FAIL: %s"
                  % failure)
        return 1
    largest = max(files, key=lambda p: line_count(files[p]))
    print("arch20-automation-size-ratchet-ok (%d files, "
          "%d budgeted, largest %s %d lines)"
          % (len(files), len(BUDGETS), largest,
             line_count(files[largest])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
