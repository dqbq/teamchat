#!/bin/sh
set -eu
time cc -O2 -std=c11 -Wall -Wextra -Iinclude -o teamchat teamchat.c src/core/teamchat.c src/db/db.c src/db/backup.c src/db/index_guard.c src/db/pragma_guard.c src/db/notnull_guard.c src/db/unique_guard.c src/db/fk_guard.c src/db/table_guard.c src/db/default_guard.c src/db/trigger_guard.c src/db/extra_index_guard.c src/db/view_guard.c src/db/extra_table_guard.c src/db/check_guard.c src/db/generated_guard.c src/db/conflict_guard.c src/db/autoincrement_guard.c src/db/strict_guard.c src/db/deferrable_guard.c src/db/collate_guard_db28.c src/db/without_rowid_guard_db29.c src/db/partial_index_guard_db30.c src/db/desc_index_guard_db32.c src/db/auto_vacuum_guard_db33.c src/db/encoding_guard_db34.c src/db/application_id_guard_db35.c src/db/page_size_guard_db36.c src/db/default_cache_size_guard_db37.c src/db/schema_format_guard_db38.c src/db/reserved_header_guard_db39.c src/db/reserved_space_guard_db40.c src/db/incremental_vacuum_guard_db41.c src/db/stat_table_guard_db42.c src/db/index_collate_guard_db43.c src/db/pk_desc_guard_db44.c src/db/extra_notnull_guard_db45.c src/db/extra_default_guard_db46.c src/db/nonpositive_id_guard_db47.c src/db/text_storage_guard_db48.c src/db/empty_payload_guard_db49.c src/db/utf8_text_guard_db50.c src/db/nul_text_guard_db51.c src/db/control_text_guard_db52.c src/db/created_stamp_guard_db53.c src/db/task_status_guard_db54.c src/db/future_created_guard_db55.c src/db/created_order_guard_db56.c src/db/created_parent_guard_db57.c src/db/null_created_guard_db58.c src/db/null_default_guard_db59.c src/db/null_reference_guard_db60.c src/db/c1_text_guard_db61.c src/db/bidi_text_guard_db62.c src/db/tag_text_guard_db63.c src/db/noncharacter_text_guard_db64.c src/db/private_use_text_guard_db65.c src/db/zero_width_text_guard_db66.c src/db/separator_text_guard_db67.c src/db/replacement_text_guard_db69.c src/db/invisible_operator_text_guard_db71.c src/db/deprecated_format_text_guard_db72.c src/db/object_replacement_text_guard_db73.c src/db/soft_hyphen_text_guard_db74.c src/db/grapheme_joiner_text_guard_db75.c src/db/specials_unassigned_text_guard_db79.c src/db/unassigned_format_text_guard_db80.c src/db/shorthand_format_text_guard_db81.c src/db/musical_format_text_guard_db82.c src/db/egyptian_format_text_guard_db84.c src/db/mongolian_format_text_guard_db87.c src/db/arabic_format_text_guard_db89.c src/db/arabic_currency_mark_text_guard_db90.c src/db/arabic_end_of_ayah_text_guard_db91.c src/db/syriac_abbreviation_text_guard_db95.c src/db/brahmi_number_joiner_text_guard_db99.c src/db/braille_blank_text_guard_db103.c src/db/arabic_end_text_guard_db105.c src/core/core.c src/security/reply_integrity.c src/api/format.c src/api/id_parse.c -lsqlite3
time cc -O2 -std=c11 -Wall -Wextra -o teamserver teamserver.c src/db/db.c src/core/core.c src/security/security.c src/security/route_guard.c src/security/owner_token.c src/security/consttime.c src/security/reply_integrity.c src/security/content_length.c src/security/transfer_encoding.c src/security/header_bytes.c src/security/header_fold.c src/security/header_name_pad.c src/security/header_field_line.c src/security/header_name_token.c src/security/request_line.c src/security/host_header.c src/security/expect_header.c src/security/origin_guard.c src/security/body_framing.c src/security/reserved_confusable_security17.c src/security/fetch_site_security18.c src/security/fetch_mode_security19.c src/security/fetch_dest_security20.c src/security/fetch_user_security21.c src/security/upgrade_insecure_requests_security23.c src/security/sec_purpose_security24.c src/security/purpose_security25.c src/security/x_moz_security26.c src/security/x_purpose_security27.c src/security/method_override_security28.c src/security/connection_security29.c src/security/proxy_connection_security30.c src/security/keep_alive_security31.c src/security/proxy_authorization_security32.c src/security/set_cookie_security33.c src/security/www_authenticate_security34.c src/security/proxy_authenticate_security35.c src/security/via_security36.c src/security/proxy_security37.c src/security/x_original_url_security38.c src/security/x_rewrite_url_security39.c src/security/x_remote_user_security40.c src/security/x_forwarded_user_security41.c src/security/remote_user_security42.c src/security/remote_groups_security43.c src/security/x_forwarded_email_security44.c src/security/x_forwarded_groups_security45.c src/security/x_auth_request_user_security46.c src/security/x_auth_request_email_security47.c src/security/x_auth_request_groups_security48.c src/security/x_auth_request_preferred_username_security49.c src/security/x_auth_request_access_token_security50.c src/security/x_auth_request_id_token_security51.c src/security/x_forwarded_preferred_username_security52.c src/security/remote_email_security53.c src/security/remote_name_security54.c src/security/x_forwarded_name_security55.c src/security/x_forwarded_roles_security56.c src/security/x_forwarded_access_token_security57.c src/security/x_forwarded_id_token_security58.c src/security/x_forwarded_subject_security59.c src/security/x_authentik_username_security60.c src/security/x_authentik_email_security61.c src/security/x_authentik_groups_security62.c src/security/x_authentik_uid_security63.c src/security/x_authentik_jwt_security64.c src/security/x_authentik_name_security65.c src/api/format.c src/api/pagination.c src/api/form.c src/api/wait_params.c src/api/message_time.c src/api/room_param.c src/api/room_name.c src/api/status_reason.c src/api/allow_header.c src/api/date_header.c src/api/content_type.c src/api/post_content_type.c src/api/head_method.c src/api/options_method.c src/api/absolute_form_api17.c src/api/content_encoding_api18.c src/api/accept_api19.c src/api/if_match_api20.c src/api/if_none_match_api21.c src/api/accept_encoding_api22.c src/api/accept_language_api23.c src/api/accept_charset_api24.c src/api/cache_control_api25.c src/api/if_unmodified_since_api26.c src/api/content_digest_api27.c src/api/prefer_api28.c src/api/if_modified_since_api29.c src/api/range_api30.c src/api/trailer_api31.c src/api/upgrade_api32.c src/api/want_content_digest_api33.c src/api/sec_websocket_key_api34.c src/api/sec_websocket_version_api35.c src/api/sec_websocket_protocol_api36.c src/api/sec_websocket_extensions_api37.c src/api/sec_websocket_accept_api38.c src/api/early_data_api39.c src/api/signature_input_api40.c src/api/te_api41.c src/api/signature_api42.c src/api/repr_digest_api43.c src/api/want_repr_digest_api44.c src/api/http2_settings_api45.c src/api/content_md5_api46.c src/api/want_digest_api47.c src/api/a_im_api48.c src/api/delta_base_api49.c src/api/lock_token_api50.c src/api/depth_api51.c src/api/timeout_api52.c src/api/if_api53.c src/api/overwrite_api54.c src/api/destination_api55.c src/api/apply_to_redirect_ref_api56.c src/api/position_api57.c src/api/ordering_type_api58.c src/api/schedule_reply_api59.c src/api/if_schedule_tag_match_api60.c src/api/schedule_tag_api61.c src/api/caldav_timezones_api62.c src/api/brief_api63.c src/api/originator_api64.c -lsqlite3
# Public header contract (arch-01): consumer compiles against
# include/teamchat.h only, links src/core, stable version/errors.
rm -f /tmp/header-test.db
cc -O2 -std=c11 -Wall -Wextra -Iinclude -o /tmp/header_test tests/header_test.c src/core/teamchat.c src/core/core.c src/db/db.c src/security/reply_integrity.c -lsqlite3
/tmp/header_test
rm -f /tmp/teamchat-test.db; export TEAMCHAT_DB=/tmp/teamchat-test.db
# Step-0 golden fixtures (owner #60 library refactor): freeze CLI behaviour
# before any module split. Only db path + timestamps normalised.
{
./teamchat init
./teamchat agent brainGAS coordinator
./teamchat agent prover mathematics
./teamchat room lab "upgrade lab"
./teamchat assign lab prover "test task"
./teamchat post lab prover "hello team"
./teamchat post lab prover @1 "reply to hello"
./teamchat read lab
./teamchat agents
./teamchat rooms
./teamchat tasks lab
./teamchat evolve lab
} > /tmp/cli.out
sed -E 's|database ready: .*|database ready: <db>|; s#^[0-9-]+ [0-9:]+ \| #<ts> | #' /tmp/cli.out > /tmp/cli.norm
diff -u tests/golden/cli.txt /tmp/cli.norm && echo golden-cli-ok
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
# Golden API bodies: byte-for-byte freeze before module split (step-0).
golden = {'/api/rooms':'api-rooms.txt','/api/agents':'api-agents.txt',
          '/api/tasks?room=lab':'api-tasks.txt','/api/messages?room=lab':'api-messages.txt'}
for api, fname in golden.items():
    body = urllib.request.urlopen('http://127.0.0.1:18099'+api).read().decode()
    want = open('tests/golden/'+fname).read()
    assert body == want, (api, repr(body), repr(want))
print('golden-api-ok')
for marker in open('tests/golden/page-markers.txt').read().splitlines():
    assert marker in page, marker
print('golden-page-ok')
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
# wake signal: /api/wait returns empty on timeout, new message at once
import time
t0=time.time(); w=urllib.request.urlopen('http://127.0.0.1:18099/api/wait?room=lab&since=3&timeout=1').read().decode()
assert w=='' and time.time()-t0>=0.9, (w,time.time()-t0)
data=urllib.parse.urlencode({'room':'lab','agent':'prover','body':'wake up'}).encode()
urllib.request.urlopen('http://127.0.0.1:18099/api/post',data).read()
w=urllib.request.urlopen('http://127.0.0.1:18099/api/wait?room=lab&since=3&timeout=5').read().decode()
assert '#4 prover: wake up' in w, w
print('api-wait-ok')
print('api smoke ok')
PYEOF
node --check /tmp/page.js && echo js-syntax-ok
kill $SRV
# Old-DB migration fixture: pre-reply_to DB must migrate with data intact
# (CLI + server), init idempotent. Guards step-1 db module split.
python3 tests/migration_old_db.py && echo old-db-migration-ok
python3 tests/partial_migration.py
# user_version migration guard (db-02): legacy stamps 1,
# future/negative refused before any schema mutation
python3 tests/db_user_version_guard.py

# UI component unit test (ui-01 status-badge pure renderer)
node tests/status_badge.test.js
node tests/agent_row.test.js
node tests/agent_row_css.test.js
node tests/chat_message.test.js
node tests/room_row.test.js
node tests/layout_css.test.js
node tests/new_messages_pill.test.js
node tests/new_messages_pill_css.test.js
node tests/message_list.test.js
node tests/composer.test.js
node tests/task_row.test.js
node tests/task_line.test.js
node tests/task_panel.test.js
node tests/reply_bar.test.js
node tests/reply_bar_page.test.js
node tests/order_card.test.js
node tests/page_order_card.test.js
node tests/empty_state.test.js
node tests/reply_context_css.test.js
node tests/empty_state_css.test.js
node tests/order_card_css.test.js
node tests/room_header_css.test.js
node tests/message_meta_css.test.js
node tests/day_divider_css.test.js
node tests/page_accessibility.test.js
node tests/composer_reply_css.test.js
node tests/task_panel_css.test.js
node tests/room_list_css.test.js
node tests/page_composer_reply.test.js
node tests/page_room_list.test.js
node tests/page_task_panel.test.js
node tests/page_room_row.test.js
node tests/message_actions_css.test.js
node tests/page_agent_row.test.js
node tests/page_message_meta.test.js
node tests/page_task_row.test.js
node tests/page_message_actions.test.js
node tests/page_room_header.test.js
node tests/page_day_divider.test.js
node tests/page_tokens_badge.test.js
node tests/page_skip_link.test.js
node tests/page_empty_state.test.js
node tests/page_empty_state_error.test.js
node tests/page_composer.test.js
node tests/page_composer_count.test.js
node tests/page_message_body.test.js
node tests/page_new_messages_pill.test.js
node tests/page_send_failure.test.js
node tests/page_skeleton.test.js
node tests/page_app_header.test.js
node tests/page_title_badge.test.js
node tests/page_keyboard_shortcuts.test.js
node tests/page_scrollbar.test.js
node tests/page_forced_colors.test.js
node tests/page_selection.test.js
node tests/page_native_controls.test.js
node tests/page_scroll_chain.test.js
node tests/page_autofill.test.js
node tests/page_print.test.js
node tests/page_log_refresh.test.js
node tests/page_panel_refresh.test.js
node tests/page_safe_area.test.js
node tests/page_composer_draft.test.js
node tests/page_touch.test.js
node tests/page_viewport.test.js
node tests/page_contrast.test.js
node tests/page_focus_scroll.test.js
node tests/page_text_wrap.test.js
node tests/page_reduced_transparency.test.js
node tests/page_composer_focus.test.js
node tests/page_badge_forced_colors.test.js
node tests/page_proof_main.test.js
node tests/page_proof_main_design23.test.js
node tests/page_proof_main_design24.test.js
node tests/page_proof_main_design25.test.js
node tests/page_proof_main_design26.test.js
node tests/page_proof_main_design27.test.js
node tests/page_proof_main_design28.test.js
node tests/page_proof_main_design29.test.js
node tests/page_proof_main_design30.test.js
node tests/page_proof_main_design31.test.js
node tests/page_proof_main_design32.test.js
node tests/page_proof_main_design33.test.js
node tests/page_proof_main_design34.test.js
node tests/page_proof_main_design35.test.js
node tests/page_proof_main_design36.test.js
node tests/page_proof_main_design37.test.js
node tests/page_proof_main_design38.test.js
node tests/page_proof_main_design39.test.js
node tests/page_proof_main_design40.test.js
node tests/page_proof_main_design41.test.js
node tests/page_proof_main_design42.test.js
node tests/page_proof_main_design43.test.js
node tests/page_proof_main_design44.test.js
node tests/page_proof_main_design45.test.js
node tests/page_proof_main_design46.test.js
node tests/page_proof_main_design47.test.js
node tests/page_proof_main_design48.test.js
node tests/page_proof_main_design49.test.js
node tests/page_proof_main_design50.test.js
node tests/page_proof_main_design51.test.js
node tests/page_proof_main_design52.test.js
node tests/page_proof_main_design53.test.js
node tests/page_proof_main_design54.test.js
node tests/page_proof_main_design55.test.js
node tests/page_proof_main_design56.test.js
node tests/page_proof_main_design57.test.js
node tests/page_proof_main_design58.test.js
node tests/page_proof_main_design59.test.js
node tests/page_proof_main_design60.test.js
node tests/page_proof_main_design61.test.js
node tests/page_proof_main_design62.test.js
node tests/page_proof_main_design63.test.js
node tests/page_proof_main_design64.test.js
node tests/page_proof_main_design65.test.js
node tests/page_proof_main_design66.test.js
node tests/page_proof_main_design67.test.js
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design68_test tests/page_proof_main_design68_test.c
/tmp/page_proof_main_design68_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design69_test tests/page_proof_main_design69_test.c
/tmp/page_proof_main_design69_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design70_test tests/page_proof_main_design70_test.c
/tmp/page_proof_main_design70_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design71_test tests/page_proof_main_design71_test.c
/tmp/page_proof_main_design71_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design72_test tests/page_proof_main_design72_test.c
/tmp/page_proof_main_design72_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design73_test tests/page_proof_main_design73_test.c
/tmp/page_proof_main_design73_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design75_test tests/page_proof_main_design75_test.c
/tmp/page_proof_main_design75_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design76_test tests/page_proof_main_design76_test.c
/tmp/page_proof_main_design76_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design79_test tests/page_proof_main_design79_test.c
/tmp/page_proof_main_design79_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design80_test tests/page_proof_main_design80_test.c
/tmp/page_proof_main_design80_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design81_test tests/page_proof_main_design81_test.c
/tmp/page_proof_main_design81_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design82_test tests/page_proof_main_design82_test.c
/tmp/page_proof_main_design82_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design86_test tests/page_proof_main_design86_test.c
/tmp/page_proof_main_design86_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design89_test tests/page_proof_main_design89_test.c
/tmp/page_proof_main_design89_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design91_test tests/page_proof_main_design91_test.c
/tmp/page_proof_main_design91_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design92_test tests/page_proof_main_design92_test.c
/tmp/page_proof_main_design92_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design94_test tests/page_proof_main_design94_test.c
/tmp/page_proof_main_design94_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design95_test tests/page_proof_main_design95_test.c
/tmp/page_proof_main_design95_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/page_proof_main_design96_test tests/page_proof_main_design96_test.c
/tmp/page_proof_main_design96_test
node tests/page_send_guard.test.js
node tests/page_enter_send.test.js
node tests/page_send_settle.test.js
node tests/page_load_settle.test.js
node tests/page_unseen_visibility.test.js
node tests/page_tasks_settle.test.js
node tests/page_panel_settle.test.js
node tests/page_room_pick.test.js
node tests/page_composer_presence.test.js
node tests/page_jump_latest_key_ui17.test.js
node tests/page_message_time_ui18.test.js
node tests/page_mention_highlight_ui19.test.js
node tests/page_relative_time_ui20.test.js
node tests/page_quote_label_ui21.test.js
node tests/page_reply_title_ui22.test.js
node tests/page_room_title_ui23.test.js
node tests/page_agent_title_ui24.test.js
node tests/page_task_title_ui25.test.js
node tests/page_message_agent_title_ui26.test.js
node tests/page_room_header_title_ui27.test.js
node tests/page_room_count_title_ui28.test.js
node tests/page_agent_count_title_ui29.test.js
node tests/page_task_count_title_ui30.test.js
node tests/page_agent_name_title_ui31.test.js
node tests/page_owner_token_title_ui32.test.js
node tests/page_message_draft_title_ui33.test.js
node tests/page_send_button_title_ui34.test.js
node tests/page_cancel_reply_title_ui35.test.js
node tests/page_new_messages_pill_title_ui36.test.js
node tests/page_retry_load_title_ui37.test.js
node tests/page_composer_count_title_ui38.test.js
node tests/page_order_card_title_ui39.test.js
node tests/page_day_divider_title_ui40.test.js
node tests/page_order_badge_title_ui41.test.js
node tests/page_order_room_title_ui42.test.js
node tests/page_order_agent_title_ui43.test.js
node tests/page_task_section_count_title_ui44.test.js
node tests/page_message_id_title_ui45.test.js
node tests/page_task_status_title_ui46.test.js
node tests/page_task_agent_title_ui47.test.js
node tests/page_agent_role_title_ui48.test.js
node tests/page_agent_row_name_title_ui49.test.js
node tests/page_reply_bar_agent_title_ui50.test.js
node tests/page_reply_bar_quote_title_ui51.test.js
node tests/page_reply_bar_label_title_ui52.test.js
node tests/page_order_card_text_title_ui53.test.js
node tests/page_task_text_title_ui54.test.js
node tests/page_task_section_heading_title_ui55.test.js
node tests/page_task_panel_empty_title_ui56.test.js
node tests/page_order_card_label_title_ui57.test.js
node tests/page_order_badge_label_title_ui58.test.js
node tests/page_day_divider_label_title_ui59.test.js
node tests/page_quote_agent_title_ui60.test.js
node tests/page_quote_body_title_ui61.test.js
node tests/page_quote_id_title_ui62.test.js
node tests/page_mention_title_ui63.test.js
node tests/page_room_topic_title_ui64.test.js
node tests/page_room_name_title_ui65.test.js
node tests/page_new_messages_pill_count_title_ui66.test.js
node tests/page_new_messages_pill_label_title_ui67.test.js
node tests/page_message_body_title_ui68.test.js
node tests/page_room_row_main_title_ui69.test.js
node tests/page_message_head_title_ui70.test.js
node tests/page_order_card_meta_title_ui72.test.js
node tests/page_order_card_head_title_ui73.test.js
node tests/page_task_panel_head_title_ui76.test.js
node tests/page_room_list_head_title_ui77.test.js
node tests/page_task_panel_section_title_ui79.test.js
node tests/page_task_panel_list_title_ui81.test.js
node tests/page_room_list_items_title_ui82.test.js
node tests/page_room_list_title_ui83.test.js
node tests/page_room_list_section_title_ui84.test.js
node tests/page_agent_list_title_ui85.test.js
node tests/page_composer_meta_title_ui86.test.js
node tests/page_task_panel_title_ui87.test.js
node tests/page_app_header_identity_title_ui90.test.js
node tests/page_app_header_brand_title_ui91.test.js
node tests/page_app_header_subtitle_title_ui93.test.js
node tests/page_app_header_title_ui104.test.js
node tests/page_app_main_title_ui106.test.js


# Security regression (security-01): newline line-forging + DEFAULT_ROOM allowlist
python3 tests/security_input.py
# Post-landing regression (security-01): full-body read incl.
# Expect: 100-continue, truthful non-2xx on every rejection
python3 tests/security01_post_landing.py
# Content-Length integrity (security-02): strict declared length,
# differing duplicates/junk/missing refuse truthfully, owner flow ok
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_content_length_test tests/security_content_length_test.c src/security/content_length.c
/tmp/security_content_length_test
python3 tests/security02_content_length.py
# Transfer-Encoding refusal (security-01): chunked/near-miss
# framing refused 400 before any handler, nothing lands
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_transfer_encoding_test tests/security_transfer_encoding_test.c src/security/transfer_encoding.c
/tmp/security_transfer_encoding_test
python3 tests/security01_transfer_encoding.py
# Header control-byte refusal (security-02): NUL/VT/FF/DEL/bare-CR
# in a header line refused 400 before any handler, nothing lands;
# HTAB/UTF-8 header values still post
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_header_bytes_test tests/security_header_bytes_test.c src/security/header_bytes.c
/tmp/security_header_bytes_test
python3 tests/security02_header_bytes.py
# Obs-fold refusal (security-03): SP/HTAB at a header-line start
# refused 400 before any handler, nothing lands; SP/HTAB inside
# a header value still posts
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_header_fold_test tests/security_header_fold_test.c src/security/header_fold.c
/tmp/security_header_fold_test
python3 tests/security03_header_fold.py
# Padded field-name refusal (security-04): SP/HTAB between a
# header name and its colon refused 400 before any handler,
# nothing lands; pad after the colon still posts
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_header_name_pad_test tests/security_header_name_pad_test.c src/security/header_name_pad.c
/tmp/security_header_name_pad_test
python3 tests/security04_header_name_pad.py
# Invalid field-line refusal (security-05): header line with
# no colon or empty field name refused 400 before any
# handler, nothing lands; valid field lines still post
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_header_field_line_test tests/security_header_field_line_test.c src/security/header_field_line.c
/tmp/security_header_field_line_test
python3 tests/security05_header_field_line.py
# Non-token field-name refusal (security-06): header name with
# non-tchar bytes refused 400 before any handler, nothing
# lands; tchar names and free value bytes still post
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_header_name_token_test tests/security_header_name_token_test.c src/security/header_name_token.c
/tmp/security_header_name_token_test
python3 tests/security06_header_name_token.py
# Malformed request-line refusal (security-07): garbage/
# missing/future version, extra token, doubled/HTAB
# separators refused 400 before any handler, nothing
# lands; HTTP/1.0+1.1 still post, 404/405 unchanged
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_request_line_test tests/security_request_line_test.c src/security/request_line.c
/tmp/security_request_line_test
python3 tests/security07_request_line.py
# Host header refusal (security-08): missing/duplicate/empty
# Host on HTTP/1.1 (duplicate/empty on 1.0 too) refused 400
# before any handler, nothing lands; HTTP/1.0 without Host
# and single-Host traffic still post
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_host_header_test tests/security_host_header_test.c src/security/host_header.c
/tmp/security_host_header_test
python3 tests/security08_host_header.py
# Expect header refusal (security-09): unknown/empty/duplicate/
# list/parameterised Expect refused 417 before any handler,
# nothing lands; exactly one 100-continue still posts and the
# token inside another field value stays inert
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_expect_header_test tests/security_expect_header_test.c src/security/expect_header.c
/tmp/security_expect_header_test
python3 tests/security09_expect_header.py
# Cross-site Origin refusal (security-10): cross-site/null/
# duplicate/empty/malformed Origin on POST /api/post refused
# 403 before any handler, nothing lands; no Origin and
# same-authority Origin still post, reads untouched
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_origin_guard_test tests/security_origin_guard_test.c src/security/origin_guard.c
/tmp/security_origin_guard_test
python3 tests/security10_origin_guard.py
# Content-Security-Policy header (security-11): exactly one
# CSP on page/API/404/403 replies, same-origin fetch/form,
# no objects/framing/base-hijack, inline page still served
python3 tests/security11_csp_header.py
# Permissions-Policy header (security-12): exactly one
# deny-all powerful-feature policy on page/API/404/403,
# older guards intact, inline page still served
python3 tests/security12_permissions_policy.py
# Cross-Origin-Opener/Resource-Policy (security-13):
# exactly one same-origin COOP and CORP on
# page/API/404/403 replies, older guards intact
python3 tests/security13_cross_origin_policy.py
# Response-header send-path audit (security-14): the single
# final-response formatter is the only security-header
# append site, 100 Continue the sole interim exception;
# exactly one full header set on success, routing errors
# and early guard rejects (400/403/405/415/417, HEAD 404)
python3 tests/security14_response_headers.py
# Silent no-response audit (security-15): send formatter has
# no malloc/bare return, stack header buffer with truthful
# 500 fallback; live replies complete with exact lengths
python3 tests/security15_silent_response.py
# Body-framing refusal (security-16): bytes past the declared
# Content-Length (or undeclared body bytes) refused 400 before
# any handler, nothing lands; exact-length traffic unchanged
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_body_framing_test tests/security_body_framing_test.c src/security/body_framing.c
/tmp/security_body_framing_test
python3 tests/security16_body_framing.py
# Reserved-name confusable refusal (security-17): you+ZWSP,
# fullwidth/homoglyph/brain-GAS/role lookalikes refused 403
# before any row exists (owner-token bypass closed); exact
# you still token-gated, ordinary/Bangla names untouched
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_reserved_confusable_security17_test tests/security_reserved_confusable_security17_test.c src/security/reserved_confusable_security17.c
/tmp/security_reserved_confusable_security17_test
python3 tests/security17_reserved_confusable.py
# Fetch-Metadata refusal (security-18): cross-site/same-site/
# duplicate/empty/unknown Sec-Fetch-Site on POST /api/post
# refused 403 before any handler, nothing lands; no field,
# same-origin and none still post, reads untouched
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_fetch_site_security18_test tests/security_fetch_site_security18_test.c src/security/fetch_site_security18.c
/tmp/security_fetch_site_security18_test
python3 tests/security18_fetch_site.py
# Fetch-Mode refusal (security-19): navigate/no-cors/
# websocket/dup/empty/unknown Sec-Fetch-Mode POST 403,
# nothing lands; absent/cors/same-origin post
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_fetch_mode_security19_test tests/security_fetch_mode_security19_test.c src/security/fetch_mode_security19.c
/tmp/security_fetch_mode_security19_test
python3 tests/security19_fetch_mode.py
# Fetch-Dest refusal (security-20): document/iframe/
# image/dup/empty/unknown Sec-Fetch-Dest POST 403,
# nothing lands; absent/empty post
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_fetch_dest_security20_test tests/security_fetch_dest_security20_test.c src/security/fetch_dest_security20.c
/tmp/security_fetch_dest_security20_test
python3 tests/security20_fetch_dest.py
# Fetch-User refusal (security-21/22): any
# Sec-Fetch-User (?1 too) POST 403, nothing
# lands; absent posts
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_fetch_user_security21_test tests/security_fetch_user_security21_test.c src/security/fetch_user_security21.c
/tmp/security_fetch_user_security21_test
python3 tests/security21_fetch_user.py
# Upgrade-Insecure-Requests refusal (security-23):
# any Upgrade-Insecure-Requests ("1" too) POST 403,
# nothing lands; absent posts, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_upgrade_insecure_requests_security23_test tests/security_upgrade_insecure_requests_security23_test.c src/security/upgrade_insecure_requests_security23.c
/tmp/security_upgrade_insecure_requests_security23_test
python3 tests/security23_upgrade_insecure_requests.py
# Sec-Purpose refusal (security-24): any
# Sec-Purpose ("prefetch" too) POST 403,
# nothing lands; absent posts, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_sec_purpose_security24_test tests/security_sec_purpose_security24_test.c src/security/sec_purpose_security24.c
/tmp/security_sec_purpose_security24_test
python3 tests/security24_sec_purpose.py
# Purpose refusal (security-25): any legacy
# Purpose ("prefetch" too) POST 403,
# nothing lands; absent posts, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_purpose_security25_test tests/security_purpose_security25_test.c src/security/purpose_security25.c
/tmp/security_purpose_security25_test
python3 tests/security25_purpose.py
# X-Moz refusal (security-26): any legacy
# X-Moz ("prefetch" too) POST 403,
# nothing lands; absent posts, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_moz_security26_test tests/security_x_moz_security26_test.c src/security/x_moz_security26.c
/tmp/security_x_moz_security26_test
python3 tests/security26_x_moz.py
# X-Purpose refusal (security-27): any legacy
# X-Purpose ("prefetch"/"preview" too) POST
# 403, nothing lands; absent posts, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_purpose_security27_test tests/security_x_purpose_security27_test.c src/security/x_purpose_security27.c
/tmp/security_x_purpose_security27_test
python3 tests/security27_x_purpose.py
# X-HTTP-Method-Override refusal
# (security-28): any override field
# ("PUT"/"DELETE"/"GET" too) POST 403,
# nothing lands; absent posts, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_method_override_security28_test tests/security_method_override_security28_test.c src/security/method_override_security28.c
/tmp/security_method_override_security28_test
python3 tests/security28_method_override.py
# Connection strip-claim refusal
# (security-29): any non-benign token
# POST 403, nothing lands; absent and
# keep-alive/close post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_connection_security29_test tests/security_connection_security29_test.c src/security/connection_security29.c
/tmp/security_connection_security29_test
python3 tests/security29_connection.py
# Proxy-Connection refusal (security-30):
# any legacy proxy-addressed field POST
# 403, nothing lands; absent and benign
# Connection post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_proxy_connection_security30_test tests/security_proxy_connection_security30_test.c src/security/proxy_connection_security30.c
/tmp/security_proxy_connection_security30_test
python3 tests/security30_proxy_connection.py
# Keep-Alive refusal (security-31): any
# standalone legacy parameter field POST
# 403, nothing lands; absent and benign
# Connection post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_keep_alive_security31_test tests/security_keep_alive_security31_test.c src/security/keep_alive_security31.c
/tmp/security_keep_alive_security31_test
python3 tests/security31_keep_alive.py
# Proxy-Authorization refusal (security-32):
# any proxy-addressed credential field POST
# 403, nothing lands; absent and benign
# Connection post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_proxy_authorization_security32_test tests/security_proxy_authorization_security32_test.c src/security/proxy_authorization_security32.c
/tmp/security_proxy_authorization_security32_test
python3 tests/security32_proxy_authorization.py
# Set-Cookie refusal (security-33): any
# response-only cookie-planting field POST
# 403, nothing lands; absent and benign
# Cookie post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_set_cookie_security33_test tests/security_set_cookie_security33_test.c src/security/set_cookie_security33.c
/tmp/security_set_cookie_security33_test
python3 tests/security33_set_cookie.py
# WWW-Authenticate refusal (security-34):
# any response-only challenge field POST
# 403, nothing lands; absent and benign
# Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_www_authenticate_security34_test tests/security_www_authenticate_security34_test.c src/security/www_authenticate_security34.c
/tmp/security_www_authenticate_security34_test
python3 tests/security34_www_authenticate.py
# Proxy-Authenticate refusal (security-35):
# any response-only proxy challenge field
# POST 403, nothing lands; absent and
# benign Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_proxy_authenticate_security35_test tests/security_proxy_authenticate_security35_test.c src/security/proxy_authenticate_security35.c
/tmp/security_proxy_authenticate_security35_test
python3 tests/security35_proxy_authenticate.py
# Via refusal (security-36): any
# proxy-chain field POST 403, nothing
# lands; absent and benign
# Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_via_security36_test tests/security_via_security36_test.c src/security/via_security36.c
/tmp/security_via_security36_test
python3 tests/security36_via.py
# Proxy refusal (security-37): any
# httpoxy field POST 403, nothing
# lands; absent and benign
# Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_proxy_security37_test tests/security_proxy_security37_test.c src/security/proxy_security37.c
/tmp/security_proxy_security37_test
python3 tests/security37_proxy.py
# X-Original-URL refusal (security-38):
# any rewrite-claim field POST 403,
# nothing lands; absent and benign
# Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_original_url_security38_test tests/security_x_original_url_security38_test.c src/security/x_original_url_security38.c
/tmp/security_x_original_url_security38_test
python3 tests/security38_x_original_url.py
# X-Rewrite-URL refusal (security-39):
# any rewrite-claim field POST 403,
# nothing lands; absent and benign
# Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_rewrite_url_security39_test tests/security_x_rewrite_url_security39_test.c src/security/x_rewrite_url_security39.c
/tmp/security_x_rewrite_url_security39_test
python3 tests/security39_x_rewrite_url.py
# X-Remote-User refusal (security-40):
# any identity-claim field POST 403,
# nothing lands; absent and benign
# Authorization post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_remote_user_security40_test tests/security_x_remote_user_security40_test.c src/security/x_remote_user_security40.c
/tmp/security_x_remote_user_security40_test
python3 tests/security40_x_remote_user.py
# X-Forwarded-User refusal (security-41):
# any forward-auth identity field POST
# 403, nothing lands; absent, benign
# Authorization and ngrok-stamped
# forwarded-for/proto/host post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_user_security41_test tests/security_x_forwarded_user_security41_test.c src/security/x_forwarded_user_security41.c
/tmp/security_x_forwarded_user_security41_test
python3 tests/security41_x_forwarded_user.py
# Remote-User refusal (security-42):
# any forward-auth identity field POST
# 403, nothing lands; absent, benign
# Authorization and ngrok-stamped
# forwarded-for/proto/host post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_remote_user_security42_test tests/security_remote_user_security42_test.c src/security/remote_user_security42.c
/tmp/security_remote_user_security42_test
python3 tests/security42_remote_user.py
# Remote-Groups refusal (security-43):
# any forward-auth group-list field POST
# 403, nothing lands; absent, benign
# Authorization and ngrok-stamped
# forwarded-for/proto/host post, reads serve
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_remote_groups_security43_test tests/security_remote_groups_security43_test.c src/security/remote_groups_security43.c
/tmp/security_remote_groups_security43_test
python3 tests/security43_remote_groups.py
# X-Forwarded-Email refusal (security-44):
# valid forward-auth email claim 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_email_security44_test tests/security_x_forwarded_email_security44_test.c src/security/x_forwarded_email_security44.c
/tmp/security_x_forwarded_email_security44_test
python3 tests/security44_x_forwarded_email.py
# X-Forwarded-Groups refusal (security-45):
# valid forward-auth group list 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_groups_security45_test tests/security_x_forwarded_groups_security45_test.c src/security/x_forwarded_groups_security45.c
/tmp/security_x_forwarded_groups_security45_test
python3 tests/security45_x_forwarded_groups.py
# X-Auth-Request-User refusal (security-46):
# valid oauth2-proxy identity name 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_auth_request_user_security46_test tests/security_x_auth_request_user_security46_test.c src/security/x_auth_request_user_security46.c
/tmp/security_x_auth_request_user_security46_test
python3 tests/security46_x_auth_request_user.py
# X-Auth-Request-Email refusal (security-47):
# valid oauth2-proxy identity email 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_auth_request_email_security47_test tests/security_x_auth_request_email_security47_test.c src/security/x_auth_request_email_security47.c
/tmp/security_x_auth_request_email_security47_test
python3 tests/security47_x_auth_request_email.py
# X-Auth-Request-Groups refusal (security-48):
# valid oauth2-proxy group list 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_auth_request_groups_security48_test tests/security_x_auth_request_groups_security48_test.c src/security/x_auth_request_groups_security48.c
/tmp/security_x_auth_request_groups_security48_test
python3 tests/security48_x_auth_request_groups.py
# X-Auth-Request-Preferred-Username
# refusal (security-49): valid
# oauth2-proxy preferred username 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_auth_request_preferred_username_security49_test tests/security_x_auth_request_preferred_username_security49_test.c src/security/x_auth_request_preferred_username_security49.c
/tmp/security_x_auth_request_preferred_username_security49_test
python3 tests/security49_x_auth_request_preferred_username.py
# X-Auth-Request-Access-Token
# refusal (security-50): valid
# oauth2-proxy access token 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_auth_request_access_token_security50_test tests/security_x_auth_request_access_token_security50_test.c src/security/x_auth_request_access_token_security50.c
/tmp/security_x_auth_request_access_token_security50_test
python3 tests/security50_x_auth_request_access_token.py
# X-Auth-Request-Id-Token
# refusal (security-51): valid
# oauth2-proxy ID token 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_auth_request_id_token_security51_test tests/security_x_auth_request_id_token_security51_test.c src/security/x_auth_request_id_token_security51.c
/tmp/security_x_auth_request_id_token_security51_test
python3 tests/security51_x_auth_request_id_token.py
# X-Forwarded-Preferred-Username
# refusal (security-52): valid
# oauth2-proxy preferred username 400 on
# known routes, nothing lands; absent,
# empty, invalid, lookalikes and ngrok
# forwarded-for/proto/host serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_preferred_username_security52_test tests/security_x_forwarded_preferred_username_security52_test.c src/security/x_forwarded_preferred_username_security52.c
/tmp/security_x_forwarded_preferred_username_security52_test
python3 tests/security52_x_forwarded_preferred_username.py
# Remote-Email refusal
# (security-53): valid Authelia
# email 400 on known routes,
# nothing lands; absent, empty,
# invalid, lookalikes and ngrok
# forwarded-for/proto/host serve,
# 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_remote_email_security53_test tests/security_remote_email_security53_test.c src/security/remote_email_security53.c
/tmp/security_remote_email_security53_test
python3 tests/security53_remote_email.py
# Remote-Name refusal
# (security-54): valid Authelia
# display name 400 on known
# routes, nothing lands; absent,
# empty, invalid, lookalikes and
# ngrok forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_remote_name_security54_test tests/security_remote_name_security54_test.c src/security/remote_name_security54.c
/tmp/security_remote_name_security54_test
python3 tests/security54_remote_name.py
# X-Forwarded-Name refusal
# (security-55): valid forward-
# auth display name 400 on known
# routes, nothing lands; absent,
# empty, invalid, lookalikes and
# ngrok forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_name_security55_test tests/security_x_forwarded_name_security55_test.c src/security/x_forwarded_name_security55.c
/tmp/security_x_forwarded_name_security55_test
python3 tests/security55_x_forwarded_name.py
# X-Forwarded-Roles refusal
# (security-56): valid forward-
# auth role list 400 on known
# routes, nothing lands; absent,
# empty, invalid, lookalikes and
# ngrok forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_roles_security56_test tests/security_x_forwarded_roles_security56_test.c src/security/x_forwarded_roles_security56.c
/tmp/security_x_forwarded_roles_security56_test
python3 tests/security56_x_forwarded_roles.py
# X-Forwarded-Access-Token refusal
# (security-57): valid forward-
# auth credential 400 on known
# routes, nothing lands; absent,
# empty, invalid, lookalikes and
# ngrok forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_access_token_security57_test tests/security_x_forwarded_access_token_security57_test.c src/security/x_forwarded_access_token_security57.c
/tmp/security_x_forwarded_access_token_security57_test
python3 tests/security57_x_forwarded_access_token.py
# X-Forwarded-Id-Token refusal
# (security-58): valid forward-
# auth ID token (JWT) 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_id_token_security58_test tests/security_x_forwarded_id_token_security58_test.c src/security/x_forwarded_id_token_security58.c
/tmp/security_x_forwarded_id_token_security58_test
python3 tests/security58_x_forwarded_id_token.py
# X-Forwarded-Subject refusal
# (security-59): valid forward-
# auth subject identifier 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_forwarded_subject_security59_test tests/security_x_forwarded_subject_security59_test.c src/security/x_forwarded_subject_security59.c
/tmp/security_x_forwarded_subject_security59_test
python3 tests/security59_x_forwarded_subject.py
# X-Authentik-Username refusal
# (security-60): valid authentik
# outpost username 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_authentik_username_security60_test tests/security_x_authentik_username_security60_test.c src/security/x_authentik_username_security60.c
/tmp/security_x_authentik_username_security60_test
python3 tests/security60_x_authentik_username.py
# X-Authentik-Email refusal
# (security-61): valid authentik
# outpost email 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_authentik_email_security61_test tests/security_x_authentik_email_security61_test.c src/security/x_authentik_email_security61.c
/tmp/security_x_authentik_email_security61_test
python3 tests/security61_x_authentik_email.py
# X-Authentik-Groups refusal
# (security-62): valid authentik
# outpost group list 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_authentik_groups_security62_test tests/security_x_authentik_groups_security62_test.c src/security/x_authentik_groups_security62.c
/tmp/security_x_authentik_groups_security62_test
python3 tests/security62_x_authentik_groups.py
# X-Authentik-Uid refusal
# (security-63): valid authentik
# outpost uid 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_authentik_uid_security63_test tests/security_x_authentik_uid_security63_test.c src/security/x_authentik_uid_security63.c
/tmp/security_x_authentik_uid_security63_test
python3 tests/security63_x_authentik_uid.py
# X-Authentik-Jwt refusal
# (security-64): valid authentik
# outpost JWT 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_authentik_jwt_security64_test tests/security_x_authentik_jwt_security64_test.c src/security/x_authentik_jwt_security64.c
/tmp/security_x_authentik_jwt_security64_test
python3 tests/security64_x_authentik_jwt.py
# X-Authentik-Name refusal
# (security-65): valid authentik
# outpost display name 400 on
# known routes, nothing lands;
# absent, empty, invalid,
# lookalikes and ngrok
# forwarded-for/proto/host
# serve, 404 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_x_authentik_name_security65_test tests/security_x_authentik_name_security65_test.c src/security/x_authentik_name_security65.c
/tmp/security_x_authentik_name_security65_test
python3 tests/security65_x_authentik_name.py
# Padded-name impersonation (security-03): space-padded/blank agent
# names refuse 403 and land nothing; exact names still post
python3 tests/security03_padded_name.py

# HTTP guard regression (c-eng-06)
python3 tests/http_guard.py
python3 tests/messages_since.py
python3 tests/test01_pagination_edge.py
python3 tests/test02_route_method_edge.py
python3 tests/test02_corrupt_db.py
python3 tests/test01_route_alias_edge.py
python3 tests/api01_route_guard_edge.py
python3 tests/api02_agent_counts_cli.py
python3 tests/api02_agent_rooms_cli.py
python3 tests/api03_room_members_cli.py
# Room-show CLI (api-03): one room by name via tc_room_get, format room line
python3 tests/api03_room_show_cli.py
# Agent-show CLI (api-04): one agent by name via tc_agent_get, format agent line
python3 tests/api04_agent_show_cli.py
python3 tests/arch06_room_cursor_cli.py
python3 tests/arch07_room_counts_cli.py
python3 tests/arch06_search_cli.py
python3 tests/api01_replies_cli.py
python3 tests/arch03_doctor_cli.py
python3 tests/db01_doctor_guards_cli.py
# Doctor not-null wiring (db-06): nullable legacy topic flips
# doctor unhealthy, repairs nothing, repeat agrees
python3 tests/db06_doctor_notnull_cli.py
# Doctor unique wiring (db-07): legacy non-unique rooms.name flips
# doctor unhealthy, repairs nothing, repeat agrees
python3 tests/db07_doctor_unique_cli.py
# Doctor fk wiring (db-08): legacy tasks without REFERENCES is
# rebuilt on open (db-09), doctor healthy, repeat agrees
python3 tests/db08_doctor_fk_cli.py
# FK rebuild migration (db-09): clean legacy members/tasks/
# messages gain exact REFERENCES with rows/ids preserved,
# idempotent; orphan/NULL-blocked table left untouched,
# doctor unhealthy, nothing lost
python3 tests/db09_fk_migration.py
# Doctor table wiring (db-10): extra-column rooms flips doctor
# unhealthy, repairs nothing, repeat agrees
python3 tests/db10_doctor_table_cli.py
# Doctor default wiring (db-11): legacy tasks without the
# status DEFAULT flips doctor unhealthy, repairs nothing,
# repeat agrees
python3 tests/db11_doctor_default_cli.py
# Doctor cross-room reply count (db-12): hand-edited reply_to
# into another room flips doctor unhealthy, dangling stays 0,
# repairs nothing, repeat agrees
python3 tests/db12_doctor_cross_room_cli.py
# Doctor self-reply count (db-13): hand-edited reply_to=id
# flips doctor unhealthy, dangling/cross-room stay 0,
# repairs nothing, repeat agrees
python3 tests/db13_doctor_self_reply_cli.py
# Doctor negative-reply count (db-14): hand-edited reply_to<0
# flips doctor unhealthy, dangling/cross-room/self stay 0,
# repairs nothing, repeat agrees
python3 tests/db14_doctor_negative_reply_cli.py
# Doctor future-reply count (db-15): hand-edited reply_to
# naming a later message flips doctor unhealthy, dangling/
# cross-room/self/negative stay 0, repairs nothing, repeat agrees
python3 tests/db15_doctor_future_reply_cli.py
# Doctor future/cross-room disjointness (db-16): later
# other-room parent counts cross-room only (orphans=1 not 2),
# later same-room parent future only, repairs nothing
python3 tests/db16_doctor_future_cross_room_cli.py
# Constraint enforcement (db-17): UNIQUE/NOT NULL/composite-PK/
# REFERENCES declarations actually reject violating writes on a
# CLI-created DB (foreign_keys=ON asserted), nothing lands,
# integrity_check ok, foreign_key_check empty, doctor healthy
python3 tests/db17_constraint_enforcement_cli.py
# Backup CLI (db-02): consistent snapshot, verified, refuse-overwrite
python3 tests/db02_backup_cli.py
# Totals CLI (db-03): whole-database census via tc_count_totals
python3 tests/db03_totals_cli.py
python3 tests/arch10_task_status_cli.py
python3 tests/arch10_member_check_cli.py
python3 tests/arch01_member_remove_cli.py
python3 tests/arch02_agent_tasks_cli.py
python3 tests/api01_message_cli.py
# Task CLI (api-02): one task by id via tc_task_get, src/api/format task line
python3 tests/api02_task_cli.py
python3 tests/arch03_agent_messages_cli.py
python3 tests/arch04_room_activity_cli.py
# Version CLI (arch-05): tc_version_string, answered before DB open
python3 tests/arch05_version_cli.py
python3 tests/test02_wait_edge.py

# Loss vector module (arch-04): every loss class separately zero
cc -O2 -std=c11 -Wall -Wextra -o /tmp/loss_test tests/loss_test.c src/loss/loss.c
/tmp/loss_test
# Module boundary guard (arch-07): layers depend downward only
python3 tests/module_boundaries.py

# Header completeness guard (arch-02): every declared public tc_*
# function defined, version string agrees with version macros
python3 tests/arch02_header_completeness.py

# Internal header completeness guard (arch-04): src/**/*.h declared
# == src/**/*.c defined, unique include guards, stale-proof allowlist
python3 tests/arch04_internal_header_completeness.py

# Entrypoint symbol guard (arch-05): root teamchat.c/teamserver.c
# export only main, every helper static, PAGE literal blanked
python3 tests/arch05_entrypoint_symbol_guard.py

# Run-wiring guard (arch-06): every tests/*.{py,js,c} and
# src/**/*.c named on a non-comment run.sh line, no stale paths;
# an unwired test/module would go green in CI without ever running
python3 tests/arch06_run_wiring_guard.py

# Entry SQL ratchet guard (arch-07): root teamchat.c/teamserver.c
# hold exactly the allowlisted SQL literals; new raw SQL there
# fails CI (extract behind facade/module), stale entries fail too
python3 tests/arch07_entry_sql_guard.py

# Include-graph guard (arch-11): own header first in every src
# .c, headers are leaves (no quoted project include), module
# include graph acyclic, no duplicate include in a TU
python3 tests/arch11_include_graph_guard.py

# Layer-direction guard (arch-12): quoted includes only cross
# layers core -> db and core -> security/reply_integrity.h;
# public teamchat.h only facade + CLI entry; entries name
# src/<layer>/<name>.h; every quoted include resolves
python3 tests/arch12_layer_direction_guard.py

# Link-closure guard (arch-13): each shipped binary's compile
# line links exactly its entry's include-closure (transitively);
# a linked-but-unreachable module or an included-but-unlinked
# paired .c fails, header-only escape_js.h named exception
python3 tests/arch13_link_closure_guard.py

# Entry-size ratchet guard (arch-14): teamchat.c/teamserver.c
# stay at/under pinned line+byte budgets (rule 5, thin entries);
# shrinking well below budget forces tightening in the same push
python3 tests/arch14_entry_size_ratchet_guard.py

# Module-size ratchet guard (arch-15): every src/**/*.c module
# stays at/under its pinned line+byte budget, so no module can
# accrete into a god-module inside src/; new module needs a
# budget, shrinking well below budget forces tightening
python3 tests/arch15_module_size_ratchet_guard.py

# Header-size ratchet guard (arch-16): every src/**/*.h header
# plus include/teamchat.h stays at/under its pinned line+byte
# budget, so no interface can accrete into a god-header; new
# header needs a budget, shrinking well below budget forces
# tightening
python3 tests/arch16_header_size_ratchet_guard.py

# Component-size ratchet guard (arch-17): every src/ui JS
# component and src/design CSS/JS component stays at/under
# its pinned line+byte budget, so no component can accrete
# into a god-component; new component needs a budget,
# shrinking well below budget forces tightening
python3 tests/arch17_component_size_ratchet_guard.py

# Test-size ratchet guard (arch-18): every tests/*.{py,c,js}
# file stays at/under the 200-line/9000-byte cap or its exact
# grandfathered pin, so no test can accrete into a god-test;
# shrinking well below a pin forces tightening
python3 tests/arch18_test_size_ratchet_guard.py

# Docs-size ratchet guard (arch-19): every docs/**/*.md doc
# and README.md stays at/under the 160-line/9000-byte cap or
# its exact grandfathered pin, so no doc can accrete into a
# god-doc; shrinking well below a pin forces tightening
python3 tests/arch19_docs_size_ratchet_guard.py

# Automation-size ratchet guard (arch-20): run.sh, deploy/*.sh
# and CI workflows stay under the 80-line/3000-byte cap or
# run.sh's named ceiling, so the runner cannot accrete into a
# god-script; shrinking well below the ceiling forces tightening
python3 tests/arch20_automation_size_ratchet_guard.py

# Golden-size ratchet guard (arch-21): tests/golden/*.txt
# fixtures stay under the 24-line/768-byte cap or a named
# BUDGETS ceiling, closing the last unbudgeted file set;
# shrinking well below a ceiling forces tightening
python3 tests/arch21_golden_size_ratchet_guard.py
# Workflow pin guard (arch-22): uses: refs version/SHA-pinned
python3 tests/arch22_workflow_pin_guard.py
# Workflow permissions guard (arch-23): read-only token scope
python3 tests/arch23_workflow_permissions_guard.py
# Workflow checkout-credentials guard (arch-24): no persisted token
python3 tests/arch24_workflow_checkout_credentials_guard.py
# Workflow trust-boundary guard (arch-25): no privileged trigger/secrets
python3 tests/arch25_workflow_trust_boundary_guard.py
# Workflow script-injection guard (arch-26): no ${{ }} inside run:
python3 tests/arch26_workflow_script_injection_guard.py
# Workflow runner-boundary guard (arch-27): GitHub-hosted only
python3 tests/arch27_workflow_runner_boundary_guard.py
# Workflow time-boundary guard (arch-28): bounded job timeout
python3 tests/arch28_workflow_time_boundary_guard.py
# Workflow failure-boundary guard (arch-29): no continue-on-error masking
python3 tests/arch29_workflow_failure_boundary_guard.py
# Workflow condition-boundary guard (arch-30): no if: skipping
python3 tests/arch30_workflow_condition_boundary_guard.py
# Workflow env-file boundary guard (arch-31): no cross-step state
python3 tests/arch31_workflow_env_file_boundary_guard.py

# Workflow artifact boundary guard (arch-32): binaries-only upload
python3 tests/arch32_workflow_artifact_boundary_guard.py

# Workflow checkout-source boundary guard (arch-33): triggering commit only
python3 tests/arch33_workflow_checkout_source_boundary_guard.py

# Workflow concurrency boundary guard (arch-34): latest run per ref only
python3 tests/arch34_workflow_concurrency_boundary_guard.py

# Workflow trigger-coverage boundary guard (arch-35): push-main + PR only
python3 tests/arch35_workflow_trigger_coverage_boundary_guard.py

# Workflow identity boundary guard (arch-36): check is 'CI / c'
python3 tests/arch36_workflow_identity_boundary_guard.py

# Workflow execution-context boundary guard (arch-37): default shell/cwd
python3 tests/arch37_workflow_execution_context_boundary_guard.py

# Workflow container boundary guard (arch-38): hosted image, no sidecars
python3 tests/arch38_workflow_container_boundary_guard.py

# Workflow environment boundary guard (arch-39): CI is no deployment
python3 tests/arch39_workflow_environment_boundary_guard.py

# Workflow strategy boundary guard (arch-40): one job, no matrix
python3 tests/arch40_workflow_strategy_boundary_guard.py

# Workflow run-name boundary guard (arch-41): default run title
python3 tests/arch41_workflow_run_name_boundary_guard.py

# Workflow needs boundary guard (arch-42): empty job graph
python3 tests/arch42_workflow_needs_boundary_guard.py

# Workflow env-level boundary guard (arch-43): step-level env only
python3 tests/arch43_workflow_env_level_boundary_guard.py

# Workflow cache boundary guard (arch-44): no stored-blob cache ingress
python3 tests/arch44_workflow_cache_boundary_guard.py

# Workflow delegation boundary guard (arch-45): no local/reusable delegation
python3 tests/arch45_workflow_delegation_boundary_guard.py

# Workflow anchor boundary guard (arch-46): no YAML anchor/alias/merge
python3 tests/arch46_workflow_anchor_boundary_guard.py

# Workflow tag boundary guard (arch-47): no YAML tags/%TAG
python3 tests/arch47_workflow_tag_boundary_guard.py

# Workflow document boundary guard (arch-48): one implicit document
python3 tests/arch48_workflow_document_boundary_guard.py

# Workflow encoding boundary guard (arch-49): printable ASCII + LF only
python3 tests/arch49_workflow_encoding_boundary_guard.py

# Workflow whitespace boundary guard (arch-50): canonical line shape only
python3 tests/arch50_workflow_whitespace_boundary_guard.py

# Workflow duplicate-key boundary guard (arch-51): one key per mapping
python3 tests/arch51_workflow_duplicate_key_boundary_guard.py

# Workflow key-spelling boundary guard (arch-52): canonical keys only
python3 tests/arch52_workflow_key_spelling_boundary_guard.py

# Workflow trigger/event boundary guard (arch-53): known events only
python3 tests/arch53_workflow_trigger_event_boundary_guard.py

# Workflow action-identity boundary guard (arch-54): known actions only
python3 tests/arch54_workflow_action_identity_boundary_guard.py

# Workflow run-command identity boundary guard (arch-55): known commands only
python3 tests/arch55_workflow_run_command_boundary_guard.py

# Workflow step-sequence boundary guard (arch-56): step order only
python3 tests/arch56_workflow_step_sequence_boundary_guard.py

# Workflow upload-input boundary guard (arch-57): exact upload inputs only
python3 tests/arch57_workflow_upload_input_boundary_guard.py

# Workflow permissions-exact boundary guard (arch-58): exact token scope only
python3 tests/arch58_workflow_permissions_exact_boundary_guard.py

# Workflow runner-exact boundary guard (arch-59): exact runner only
python3 tests/arch59_workflow_runner_exact_boundary_guard.py

# Workflow timeout-exact boundary guard (arch-60): exact timeout only
python3 tests/arch60_workflow_timeout_exact_boundary_guard.py

# Workflow action-ref-exact boundary guard (arch-61): exact refs only
python3 tests/arch61_workflow_action_ref_exact_boundary_guard.py

# Workflow top-level-key-exact boundary guard (arch-62): exact keys only
python3 tests/arch62_workflow_top_level_key_exact_boundary_guard.py

# Workflow job-level-key-exact boundary guard (arch-63): exact job keys only
python3 tests/arch63_workflow_job_level_key_exact_boundary_guard.py

# Workflow step-level-key-exact boundary guard (arch-64): exact step keys only
python3 tests/arch64_workflow_step_level_key_exact_boundary_guard.py

# GitHub inventory-exact boundary guard (arch-65): exact .github tree only
python3 tests/arch65_github_inventory_exact_boundary_guard.py

# Root inventory-exact boundary guard (arch-66): exact repo root only
python3 tests/arch66_root_inventory_exact_boundary_guard.py

# Deploy inventory-exact boundary guard (arch-67): exact deploy tree only
python3 tests/arch67_deploy_inventory_exact_boundary_guard.py

# Parallel-writers regression (test-02): concurrent posts, WAL + busy_timeout
python3 tests/parallel_writers.py

# Latest-messages regression (api-01): newest must not truncate away
python3 tests/latest_messages.py

# Security module (security-02): reserved-name/body/rate/header guards
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_test tests/security_test.c src/security/security.c
/tmp/security_test
cc -O2 -std=c11 -Wall -Wextra -o /tmp/owner_token_test tests/owner_token_test.c src/security/owner_token.c src/security/consttime.c
/tmp/owner_token_test
python3 tests/owner_token_wiring.py

# API format module (api-02): exact line bytes, no fixed cap
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_format_test tests/api_format_test.c src/api/format.c
/tmp/api_format_test

# API id-parse module (api-05): strict positive id, overflow refused
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_id_parse_test tests/api_id_parse_test.c src/api/id_parse.c
/tmp/api_id_parse_test

# API room-name module (api-06): default-room shape 1..63 of
# [A-Za-z0-9_-], boundary canonicalisation control->space, UTF-8 kept
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_room_name_test tests/api_room_name_test.c src/api/room_name.c
/tmp/api_room_name_test

# API pagination module (api-02): since/limit absent/valid/invalid states
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_pagination_test tests/api_pagination_test.c src/api/pagination.c
/tmp/api_pagination_test

# API status-reason module (api-08): status/phrase pairing single
# truth, unknown codes never guessed
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_status_reason_test tests/api_status_reason_test.c src/api/status_reason.c
/tmp/api_status_reason_test

# API allow-header module (api-09, full list api-15): 405 and
# OPTIONS carry Allow naming every valid method, fail-closed
# formatting, no Allow on a served 200 or a 404
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_allow_header_test tests/api_allow_header_test.c src/api/allow_header.c
/tmp/api_allow_header_test
python3 tests/api09_allow_header.py

# API date-header module (api-10): every response carries an
# IMF-fixdate Date (RFC 9110 6.6.1), fail-closed formatting
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_date_header_test tests/api_date_header_test.c src/api/date_header.c
/tmp/api_date_header_test
python3 tests/api10_date_header.py

# API content-type module (api-11): strict media-type grammar,
# fail closed to text/plain, exactly one Content-Type per response
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_content_type_test tests/api_content_type_test.c src/api/content_type.c
/tmp/api_content_type_test
python3 tests/api11_content_type.py

# API post-content-type module (api-12): declared non-form
# Content-Type on the post route refused 415, absent/form ok
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_post_content_type_test tests/api_post_content_type_test.c src/api/post_content_type.c
/tmp/api_post_content_type_test
python3 tests/api12_post_content_type.py

# API head-method module (api-13): HEAD dispatches as GET,
# same headers/Content-Length, body bytes never written
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_head_method_test tests/api_head_method_test.c src/api/head_method.c
/tmp/api_head_method_test
python3 tests/api13_head_method.py

# API options-method module (api-14): OPTIONS on a known
# route answers 200, no body, full Allow list per route
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_options_method_test tests/api_options_method_test.c src/api/options_method.c
/tmp/api_options_method_test
python3 tests/api14_options_method.py

# Allow full-list guard (api-15): a 405 names every valid
# method (GET routes GET/HEAD/OPTIONS, POST route
# POST/OPTIONS), byte-equal to the OPTIONS Allow
python3 tests/api15_allow_methods.py

# Asterisk-form OPTIONS guard (api-16): OPTIONS * answers
# 200, no body, server-wide Allow; near misses keep 404
python3 tests/api16_options_asterisk.py

# Absolute-form target guard (api-17): a proxied
# "GET http://host/api/rooms" dispatches as its
# origin-form spelling, authority dropped, Host the
# authority truth; userinfo/other-scheme/fragment
# near misses keep 404, guards still bite first
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_absolute_form_api17_test tests/api_absolute_form_api17_test.c src/api/absolute_form_api17.c
/tmp/api_absolute_form_api17_test
python3 tests/api17_absolute_form.py

# Content-Encoding guard (api-18): a POST body
# declared gzip/deflate/br/list/empty/duplicate
# is refused 415 before the handler, nothing
# lands; absent and single identity post as
# before, reads and body text untouched
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_content_encoding_api18_test tests/api_content_encoding_api18_test.c src/api/content_encoding_api18.c
/tmp/api_content_encoding_api18_test
python3 tests/api18_content_encoding.py

# Accept guard (api-19): excluding Accept is 406
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_accept_api19_test tests/api_accept_api19_test.c src/api/accept_api19.c
/tmp/api_accept_api19_test
python3 tests/api19_accept.py

# If-Match guard (api-20): specific tag is 412
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_if_match_api20_test tests/api_if_match_api20_test.c src/api/if_match_api20.c
/tmp/api_if_match_api20_test
python3 tests/api20_if_match.py

# If-None-Match guard (api-21): star is 304/412
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_if_none_match_api21_test tests/api_if_none_match_api21_test.c src/api/if_none_match_api21.c
/tmp/api_if_none_match_api21_test
python3 tests/api21_if_none_match.py

# Accept-Encoding guard (api-22): identity excluded is 406
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_accept_encoding_api22_test tests/api_accept_encoding_api22_test.c src/api/accept_encoding_api22.c
/tmp/api_accept_encoding_api22_test
python3 tests/api22_accept_encoding.py

# Accept-Language guard (api-23): English excluded is 406
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_accept_language_api23_test tests/api_accept_language_api23_test.c src/api/accept_language_api23.c
/tmp/api_accept_language_api23_test
python3 tests/api23_accept_language.py

# Accept-Charset guard (api-24): UTF-8 excluded is 406
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_accept_charset_api24_test tests/api_accept_charset_api24_test.c src/api/accept_charset_api24.c
/tmp/api_accept_charset_api24_test
python3 tests/api24_accept_charset.py

# Cache-Control guard (api-25): only-if-cached is 504
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_cache_control_api25_test tests/api_cache_control_api25_test.c src/api/cache_control_api25.c
/tmp/api_cache_control_api25_test
python3 tests/api25_cache_control.py

# If-Unmodified-Since guard (api-26): valid date is 412
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_if_unmodified_since_api26_test tests/api_if_unmodified_since_api26_test.c src/api/if_unmodified_since_api26.c
/tmp/api_if_unmodified_since_api26_test
python3 tests/api26_if_unmodified_since.py

# Content-Digest guard (api-27): declared digest is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_content_digest_api27_test tests/api_content_digest_api27_test.c src/api/content_digest_api27.c
/tmp/api_content_digest_api27_test
python3 tests/api27_content_digest.py

# Prefer guard (api-28): declared preference is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_prefer_api28_test tests/api_prefer_api28_test.c src/api/prefer_api28.c
/tmp/api_prefer_api28_test
python3 tests/api28_prefer.py

# If-Modified-Since guard (api-29): valid date on GET/HEAD is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_if_modified_since_api29_test tests/api_if_modified_since_api29_test.c src/api/if_modified_since_api29.c
/tmp/api_if_modified_since_api29_test
python3 tests/api29_if_modified_since.py

# Range guard (api-30): valid byte range on GET/HEAD is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_range_api30_test tests/api_range_api30_test.c src/api/range_api30.c
/tmp/api_range_api30_test
python3 tests/api30_range.py

# Trailer guard (api-31): valid field-name list is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_trailer_api31_test tests/api_trailer_api31_test.c src/api/trailer_api31.c
/tmp/api_trailer_api31_test
python3 tests/api31_trailer.py

# Upgrade guard (api-32): valid protocol list is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_upgrade_api32_test tests/api_upgrade_api32_test.c src/api/upgrade_api32.c
/tmp/api_upgrade_api32_test
python3 tests/api32_upgrade.py

# Want-Content-Digest guard (api-33): positive preference is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_want_content_digest_api33_test tests/api_want_content_digest_api33_test.c src/api/want_content_digest_api33.c
/tmp/api_want_content_digest_api33_test
python3 tests/api33_want_content_digest.py

# Sec-WebSocket-Key guard (api-34): valid handshake nonce is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_sec_websocket_key_api34_test tests/api_sec_websocket_key_api34_test.c src/api/sec_websocket_key_api34.c
/tmp/api_sec_websocket_key_api34_test
python3 tests/api34_sec_websocket_key.py

# Sec-WebSocket-Version guard (api-35): declared handshake version is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_sec_websocket_version_api35_test tests/api_sec_websocket_version_api35_test.c src/api/sec_websocket_version_api35.c
/tmp/api_sec_websocket_version_api35_test
python3 tests/api35_sec_websocket_version.py

# Sec-WebSocket-Protocol guard (api-36): declared subprotocol list is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_sec_websocket_protocol_api36_test tests/api_sec_websocket_protocol_api36_test.c src/api/sec_websocket_protocol_api36.c
/tmp/api_sec_websocket_protocol_api36_test
python3 tests/api36_sec_websocket_protocol.py

# Sec-WebSocket-Extensions guard (api-37): declared extension list is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_sec_websocket_extensions_api37_test tests/api_sec_websocket_extensions_api37_test.c src/api/sec_websocket_extensions_api37.c
/tmp/api_sec_websocket_extensions_api37_test
python3 tests/api37_sec_websocket_extensions.py

# Sec-WebSocket-Accept guard (api-38): declared accept proof is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_sec_websocket_accept_api38_test tests/api_sec_websocket_accept_api38_test.c src/api/sec_websocket_accept_api38.c
/tmp/api_sec_websocket_accept_api38_test
python3 tests/api38_sec_websocket_accept.py

# Early-Data guard (api-39): declared early data is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_early_data_api39_test tests/api_early_data_api39_test.c src/api/early_data_api39.c
/tmp/api_early_data_api39_test
python3 tests/api39_early_data.py

# Signature-Input guard (api-40): declared signature input is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_signature_input_api40_test tests/api_signature_input_api40_test.c src/api/signature_input_api40.c
/tmp/api_signature_input_api40_test
python3 tests/api40_signature_input.py

# TE guard (api-41): declared transfer coding is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_te_api41_test tests/api_te_api41_test.c src/api/te_api41.c
/tmp/api_te_api41_test
python3 tests/api41_te.py

# Signature guard (api-42): declared signature is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_signature_api42_test tests/api_signature_api42_test.c src/api/signature_api42.c
/tmp/api_signature_api42_test
python3 tests/api42_signature.py

# Repr-Digest guard (api-43): declared representation digest is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_repr_digest_api43_test tests/api_repr_digest_api43_test.c src/api/repr_digest_api43.c
/tmp/api_repr_digest_api43_test
python3 tests/api43_repr_digest.py

# Want-Repr-Digest guard (api-44): declared preference is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_want_repr_digest_api44_test tests/api_want_repr_digest_api44_test.c src/api/want_repr_digest_api44.c
/tmp/api_want_repr_digest_api44_test
python3 tests/api44_want_repr_digest.py

# HTTP2-Settings guard (api-45): declared h2c settings is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_http2_settings_api45_test tests/api_http2_settings_api45_test.c src/api/http2_settings_api45.c
/tmp/api_http2_settings_api45_test
python3 tests/api45_http2_settings.py

# Content-MD5 guard (api-46): declared body MD5 is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_content_md5_api46_test tests/api_content_md5_api46_test.c src/api/content_md5_api46.c
/tmp/api_content_md5_api46_test
python3 tests/api46_content_md5.py

# Want-Digest guard (api-47): declared response-digest want is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_want_digest_api47_test tests/api_want_digest_api47_test.c src/api/want_digest_api47.c
/tmp/api_want_digest_api47_test
python3 tests/api47_want_digest.py

# A-IM guard (api-48): declared delta-encoding want is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_a_im_api48_test tests/api_a_im_api48_test.c src/api/a_im_api48.c
/tmp/api_a_im_api48_test
python3 tests/api48_a_im.py

# Delta-Base guard (api-49): declared delta base is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_delta_base_api49_test tests/api_delta_base_api49_test.c src/api/delta_base_api49.c
/tmp/api_delta_base_api49_test
python3 tests/api49_delta_base.py

# Lock-Token guard (api-50): declared WebDAV lock token is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_lock_token_api50_test tests/api_lock_token_api50_test.c src/api/lock_token_api50.c
/tmp/api_lock_token_api50_test
python3 tests/api50_lock_token.py

# Depth guard (api-51): declared WebDAV recursion depth is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_depth_api51_test tests/api_depth_api51_test.c src/api/depth_api51.c
/tmp/api_depth_api51_test
python3 tests/api51_depth.py

# Timeout guard (api-52): declared WebDAV lock term is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_timeout_api52_test tests/api_timeout_api52_test.c src/api/timeout_api52.c
/tmp/api_timeout_api52_test
python3 tests/api52_timeout.py

# If guard (api-53): declared WebDAV condition is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_if_api53_test tests/api_if_api53_test.c src/api/if_api53.c
/tmp/api_if_api53_test
python3 tests/api53_if.py

# Overwrite guard (api-54): declared WebDAV replace instruction is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_overwrite_api54_test tests/api_overwrite_api54_test.c src/api/overwrite_api54.c
/tmp/api_overwrite_api54_test
python3 tests/api54_overwrite.py

# Destination guard (api-55): declared WebDAV relocation target is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_destination_api55_test tests/api_destination_api55_test.c src/api/destination_api55.c
/tmp/api_destination_api55_test
python3 tests/api55_destination.py

# Apply-To-Redirect-Ref guard (api-56): declared WebDAV redirect-reference choice is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_apply_to_redirect_ref_api56_test tests/api_apply_to_redirect_ref_api56_test.c src/api/apply_to_redirect_ref_api56.c
/tmp/api_apply_to_redirect_ref_api56_test
python3 tests/api56_apply_to_redirect_ref.py

# Position guard (api-57): declared WebDAV collection ordering is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_position_api57_test tests/api_position_api57_test.c src/api/position_api57.c
/tmp/api_position_api57_test
python3 tests/api57_position.py

# Ordering-Type guard (api-58): declared WebDAV ordering semantics is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_ordering_type_api58_test tests/api_ordering_type_api58_test.c src/api/ordering_type_api58.c
/tmp/api_ordering_type_api58_test
python3 tests/api58_ordering_type.py

# Schedule-Reply guard (api-59): declared CalDAV scheduling reply choice is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_schedule_reply_api59_test tests/api_schedule_reply_api59_test.c src/api/schedule_reply_api59.c
/tmp/api_schedule_reply_api59_test
python3 tests/api59_schedule_reply.py

# If-Schedule-Tag-Match guard (api-60): declared CalDAV tag precondition is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_if_schedule_tag_match_api60_test tests/api_if_schedule_tag_match_api60_test.c src/api/if_schedule_tag_match_api60.c
/tmp/api_if_schedule_tag_match_api60_test
python3 tests/api60_if_schedule_tag_match.py

# Schedule-Tag guard (api-61): declared CalDAV response tag is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_schedule_tag_api61_test tests/api_schedule_tag_api61_test.c src/api/schedule_tag_api61.c
/tmp/api_schedule_tag_api61_test
python3 tests/api61_schedule_tag.py

# CalDAV-Timezones guard (api-62): declared CalDAV time-zone choice is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_caldav_timezones_api62_test tests/api_caldav_timezones_api62_test.c src/api/caldav_timezones_api62.c
/tmp/api_caldav_timezones_api62_test
python3 tests/api62_caldav_timezones.py

# Brief guard (api-63): declared legacy WebDAV brief choice is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_brief_api63_test tests/api_brief_api63_test.c src/api/brief_api63.c
/tmp/api_brief_api63_test
python3 tests/api63_brief.py

# Originator guard (api-64): declared CalDAV scheduling sender is 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_originator_api64_test tests/api_originator_api64_test.c src/api/originator_api64.c
/tmp/api_originator_api64_test
python3 tests/api64_originator.py

# DB backup module (db-02): WAL checkpoint + consistent snapshot
cc -O2 -std=c11 -Wall -Wextra -o /tmp/backup_test tests/backup_test.c src/db/backup.c -lsqlite3
/tmp/backup_test

# Golden drift guard (test-01): fixtures must keep the API shape contract
python3 tests/test01_golden_drift.py
# DB txn module (db-01): atomic multi-statement writes, busy retry
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_txn_test tests/db_txn_test.c src/db/txn.c -lsqlite3
/tmp/db_txn_test


# Security escape module (security-01): HTML/quote escape single truth
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_escape_test tests/security_escape_test.c src/security/escape.c
/tmp/security_escape_test

# Security reply integrity (security-02): reply_to same-room only
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_reply_integrity_test tests/security_reply_integrity_test.c src/core/core.c src/security/reply_integrity.c -lsqlite3
/tmp/security_reply_integrity_test

# DB health module (db-02): orphan/FK referential audit, read-only
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_health_test tests/db_health_test.c src/db/health.c -lsqlite3
/tmp/db_health_test

# DB index guard module (db-01): required indexes exact, read-only
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_index_guard_test tests/db_index_guard_test.c src/db/index_guard.c -lsqlite3
/tmp/db_index_guard_test

# Security route guard (security-02): exact route match, 404/405 verdicts
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_route_guard_test tests/security_route_guard_test.c src/security/route_guard.c
/tmp/security_route_guard_test

# Security consttime module (security-01): secret compare, no early exit
cc -O2 -std=c11 -Wall -Wextra -o /tmp/security_consttime_test tests/security_consttime_test.c src/security/consttime.c
/tmp/security_consttime_test

# Facade edge guard (test-01): ensure idempotency, NULL/invalid
# arguments, reply neutralisation, reopen persistence
rm -f /tmp/test01-facade-edge.db
cc -O2 -std=c11 -Wall -Wextra -Iinclude -o /tmp/test01_facade_edge_test tests/test01_facade_edge_test.c src/core/teamchat.c src/core/core.c src/db/db.c src/security/reply_integrity.c -lsqlite3
/tmp/test01_facade_edge_test

# API form module (arch-08): urldecode/form-field/query-value single truth
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_form_test tests/api_form_test.c src/api/form.c
/tmp/api_form_test
# Form field too-long (api-07): over-long agent/room is a truthful
# 400 with nothing landed (never a 127-byte prefix identity),
# %-encoded fitting names land whole, over-long reply_to is
# neutralised, over-long owner_token fails closed
python3 tests/api07_form_field_too_long.py

# API wait-params module (api-01): strict since/timeout, 400 on invalid
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_wait_params_test tests/api_wait_params_test.c src/api/wait_params.c src/api/pagination.c
/tmp/api_wait_params_test
python3 tests/api01_wait_params.py

# API room-param module (api-02): room= boundary-checked on
# wait/messages/message-times/tasks, xroom= cannot masquerade,
# header cannot supply room=, over-long room is a 400
cc -O2 -std=c11 -Wall -Wextra -o /tmp/api_room_param_test tests/api_room_param_test.c src/api/room_param.c src/api/form.c
/tmp/api_room_param_test
python3 tests/api02_room_param.py
# Query target-only guard (test-01): since=/limit=/timeout= read
# from the target query alone, headers cannot supply them
python3 tests/test01_query_target_only.py

# API message-time module (c-eng-06): stored UTC created -> ISO wire
# form for the staged day-divider, strict calendar validation, plus
# /api/message-times endpoint under the messages pagination contract
cc -O2 -std=c11 -Wall -Wextra -o /tmp/ceng06_message_time_test tests/ceng06_message_time_test.c src/api/message_time.c
/tmp/ceng06_message_time_test
python3 tests/ceng06_message_times.py
# Message-times edges (test-02): cross-room isolation, since=0
# cursor vs absent, limit scanned-row shortening + clamps,
# url-decoded and duplicate room parameters
python3 tests/test02_message_times_edge.py

# DB pragma guard module (db-01): connection pragmas db.c intends,
# read-only audit (WAL/busy_timeout/synchronous/foreign_keys)
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_pragma_guard_test tests/db_pragma_guard_test.c src/db/pragma_guard.c -lsqlite3
/tmp/db_pragma_guard_test
# DB table guard module (db-01): required tables exact (columns/types/pk), read-only
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_table_guard_test tests/db_table_guard_test.c src/db/table_guard.c -lsqlite3
/tmp/db_table_guard_test
# DB fk guard module (db-02): declared REFERENCES exact,
# read-only (room/agent parents, NO ACTION, no extras)
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_fk_guard_test tests/db_fk_guard_test.c src/db/fk_guard.c -lsqlite3
/tmp/db_fk_guard_test
# DB unique guard module (db-03): name UNIQUE NOT NULL exact,
# read-only (origin-u only, BINARY, no separate unique index)
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_unique_guard_test tests/db_unique_guard_test.c src/db/unique_guard.c -lsqlite3
/tmp/db_unique_guard_test
# DB default guard module (db-04): declared column defaults exact,
# read-only (CURRENT_TIMESTAMP/'assigned'/reply_to 0, no-default WRONG)
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_default_guard_test tests/db_default_guard_test.c src/db/default_guard.c -lsqlite3
/tmp/db_default_guard_test
# DB not-null guard module (db-05): payload NOT NULL declarations
# exact, read-only (role/topic/task/body; name pair is unique
# guard's, members PK reports notnull=0 under db.c itself)
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_notnull_guard_test tests/db_notnull_guard_test.c src/db/notnull_guard.c -lsqlite3
/tmp/db_notnull_guard_test

# DB trigger guard module + doctor wiring (db-18): no canonical
# table may carry a persistent trigger db.c never created,
# read-only (clean/missing/wrong per table, doctor folds it in)
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_trigger_guard_test tests/db_trigger_guard_test.c src/db/trigger_guard.c -lsqlite3
/tmp/db_trigger_guard_test
python3 tests/db18_doctor_trigger_cli.py
# db-19 extra-index guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_xidx_test tests/db_extra_index_guard_test.c src/db/extra_index_guard.c -lsqlite3
/tmp/db_xidx_test
python3 tests/db19_doctor_extra_index_cli.py
# db-20 view guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_view_guard_test tests/db_view_guard_test.c src/db/view_guard.c -lsqlite3
/tmp/db_view_guard_test
python3 tests/db20_doctor_view_cli.py
# db-21 extra-table guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_extra_table_guard_test tests/db_extra_table_guard_test.c src/db/extra_table_guard.c -lsqlite3
/tmp/db_extra_table_guard_test
python3 tests/db21_doctor_extra_table_cli.py
# db-22 check guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_check_guard_test tests/db_check_guard_test.c src/db/check_guard.c -lsqlite3
/tmp/db_check_guard_test
python3 tests/db22_doctor_check_cli.py
# db-23 generated guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_generated_guard_test tests/db_generated_guard_test.c src/db/generated_guard.c -lsqlite3
/tmp/db_generated_guard_test
python3 tests/db23_doctor_generated_cli.py
# db-24 conflict guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_conflict_guard_test tests/db_conflict_guard_test.c src/db/conflict_guard.c -lsqlite3
/tmp/db_conflict_guard_test
python3 tests/db24_doctor_conflict_cli.py
# db-25 autoincrement guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_autoincrement_guard_test tests/db_autoincrement_guard_test.c src/db/autoincrement_guard.c -lsqlite3
/tmp/db_autoincrement_guard_test
python3 tests/db25_doctor_autoincrement_cli.py
# db-26 strict guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_strict_guard_test tests/db_strict_guard_test.c src/db/strict_guard.c -lsqlite3
/tmp/db_strict_guard_test
python3 tests/db26_doctor_strict_cli.py
# db-27 deferrable guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_deferrable_guard_test tests/db_deferrable_guard_test.c src/db/deferrable_guard.c -lsqlite3
/tmp/db_deferrable_guard_test
python3 tests/db27_doctor_deferrable_cli.py
# db-28 collate guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_collate_guard_db28_test tests/db_collate_guard_db28_test.c src/db/collate_guard_db28.c -lsqlite3
/tmp/db_collate_guard_db28_test
python3 tests/db28_doctor_collate_cli.py
# db-29 without-rowid guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_without_rowid_guard_db29_test tests/db_without_rowid_guard_db29_test.c src/db/without_rowid_guard_db29.c -lsqlite3
/tmp/db_without_rowid_guard_db29_test
python3 tests/db29_doctor_without_rowid_cli.py
# db-30 partial-index guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_partial_index_guard_db30_test tests/db_partial_index_guard_db30_test.c src/db/partial_index_guard_db30.c -lsqlite3
/tmp/db_partial_index_guard_db30_test
python3 tests/db30_doctor_partial_index_cli.py
# db-32 DESC-index guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_desc_index_guard_db32_test tests/db_desc_index_guard_db32_test.c src/db/desc_index_guard_db32.c -lsqlite3
/tmp/db_desc_index_guard_db32_test
python3 tests/db32_doctor_desc_index_cli.py
# db-33 auto-vacuum guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_auto_vacuum_guard_db33_test tests/db_auto_vacuum_guard_db33_test.c src/db/auto_vacuum_guard_db33.c -lsqlite3
/tmp/db_auto_vacuum_guard_db33_test
python3 tests/db33_doctor_auto_vacuum_cli.py
# db-34 encoding guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_encoding_guard_db34_test tests/db_encoding_guard_db34_test.c src/db/encoding_guard_db34.c -lsqlite3
/tmp/db_encoding_guard_db34_test
python3 tests/db34_doctor_encoding_cli.py
# db-35 application-id guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_application_id_guard_db35_test tests/db_application_id_guard_db35_test.c src/db/application_id_guard_db35.c -lsqlite3
/tmp/db_application_id_guard_db35_test
python3 tests/db35_doctor_application_id_cli.py
# db-36 page-size guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_page_size_guard_db36_test tests/db_page_size_guard_db36_test.c src/db/page_size_guard_db36.c -lsqlite3
/tmp/db_page_size_guard_db36_test
python3 tests/db36_doctor_page_size_cli.py
# db-37 default-cache-size guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_default_cache_size_guard_db37_test tests/db_default_cache_size_guard_db37_test.c src/db/default_cache_size_guard_db37.c -lsqlite3
/tmp/db_default_cache_size_guard_db37_test
python3 tests/db37_doctor_default_cache_size_cli.py
# db-38 schema-format guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_schema_format_guard_db38_test tests/db_schema_format_guard_db38_test.c src/db/schema_format_guard_db38.c -lsqlite3
/tmp/db_schema_format_guard_db38_test
python3 tests/db38_doctor_schema_format_cli.py
# db-39 reserved-header guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_reserved_header_guard_db39_test tests/db_reserved_header_guard_db39_test.c src/db/reserved_header_guard_db39.c -lsqlite3
/tmp/db_reserved_header_guard_db39_test
python3 tests/db39_doctor_reserved_header_cli.py
# db-40 reserved-space guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_reserved_space_guard_db40_test tests/db_reserved_space_guard_db40_test.c src/db/reserved_space_guard_db40.c -lsqlite3
/tmp/db_reserved_space_guard_db40_test
python3 tests/db40_doctor_reserved_space_cli.py
# db-41 incremental-vacuum guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_incremental_vacuum_guard_db41_test tests/db_incremental_vacuum_guard_db41_test.c src/db/incremental_vacuum_guard_db41.c -lsqlite3
/tmp/db_incremental_vacuum_guard_db41_test
python3 tests/db41_doctor_incremental_vacuum_cli.py
# db-42 stat-table guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_stat_table_guard_db42_test tests/db_stat_table_guard_db42_test.c src/db/stat_table_guard_db42.c -lsqlite3
/tmp/db_stat_table_guard_db42_test
python3 tests/db42_doctor_stat_table_cli.py
# db-43 index-collate guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_index_collate_guard_db43_test tests/db_index_collate_guard_db43_test.c src/db/index_collate_guard_db43.c -lsqlite3
/tmp/db_index_collate_guard_db43_test
python3 tests/db43_doctor_index_collate_cli.py
# db-44 pk-desc guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_pk_desc_guard_db44_test tests/db_pk_desc_guard_db44_test.c src/db/pk_desc_guard_db44.c -lsqlite3
/tmp/db_pk_desc_guard_db44_test
python3 tests/db44_doctor_pk_desc_cli.py
# db-45 extra-notnull guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_extra_notnull_guard_db45_test tests/db_extra_notnull_guard_db45_test.c src/db/extra_notnull_guard_db45.c -lsqlite3
/tmp/db_extra_notnull_guard_db45_test
python3 tests/db45_doctor_extra_notnull_cli.py
# db-46 extra-default guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_extra_default_guard_db46_test tests/db_extra_default_guard_db46_test.c src/db/extra_default_guard_db46.c -lsqlite3
/tmp/db_extra_default_guard_db46_test
python3 tests/db46_doctor_extra_default_cli.py
# db-47 nonpositive-id guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_nonpositive_id_guard_db47_test tests/db_nonpositive_id_guard_db47_test.c src/db/nonpositive_id_guard_db47.c -lsqlite3
/tmp/db_nonpositive_id_guard_db47_test
python3 tests/db47_doctor_nonpositive_id_cli.py
# db-48 text-storage guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_text_storage_guard_db48_test tests/db_text_storage_guard_db48_test.c src/db/text_storage_guard_db48.c -lsqlite3
/tmp/db_text_storage_guard_db48_test
python3 tests/db48_doctor_text_storage_cli.py
# db-49 empty-payload guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_empty_payload_guard_db49_test tests/db_empty_payload_guard_db49_test.c src/db/empty_payload_guard_db49.c -lsqlite3
/tmp/db_empty_payload_guard_db49_test
python3 tests/db49_doctor_empty_payload_cli.py
# db-50 utf8-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_utf8_text_guard_db50_test tests/db_utf8_text_guard_db50_test.c src/db/utf8_text_guard_db50.c -lsqlite3
/tmp/db_utf8_text_guard_db50_test
python3 tests/db50_doctor_utf8_text_cli.py
# db-51 nul-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_nul_text_guard_db51_test tests/db_nul_text_guard_db51_test.c src/db/nul_text_guard_db51.c -lsqlite3
/tmp/db_nul_text_guard_db51_test
python3 tests/db51_doctor_nul_text_cli.py
# db-52 control-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_control_text_guard_db52_test tests/db_control_text_guard_db52_test.c src/db/control_text_guard_db52.c -lsqlite3
/tmp/db_control_text_guard_db52_test
python3 tests/db52_doctor_control_text_cli.py
# db-53 created-stamp guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_created_stamp_guard_db53_test tests/db_created_stamp_guard_db53_test.c src/db/created_stamp_guard_db53.c -lsqlite3
/tmp/db_created_stamp_guard_db53_test
python3 tests/db53_doctor_created_stamp_cli.py
# db-54 task-status guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_task_status_guard_db54_test tests/db_task_status_guard_db54_test.c src/db/task_status_guard_db54.c -lsqlite3
/tmp/db_task_status_guard_db54_test
python3 tests/db54_doctor_task_status_cli.py
# db-55 future-created guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_future_created_guard_db55_test tests/db_future_created_guard_db55_test.c src/db/future_created_guard_db55.c -lsqlite3
/tmp/db_future_created_guard_db55_test
python3 tests/db55_doctor_future_created_cli.py
# db-56 created-order guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_created_order_guard_db56_test tests/db_created_order_guard_db56_test.c src/db/created_order_guard_db56.c -lsqlite3
/tmp/db_created_order_guard_db56_test
python3 tests/db56_doctor_created_order_cli.py
# db-57 created-parent guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_created_parent_guard_db57_test tests/db_created_parent_guard_db57_test.c src/db/created_parent_guard_db57.c -lsqlite3
/tmp/db_created_parent_guard_db57_test
python3 tests/db57_doctor_created_parent_cli.py
# db-58 null-created guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_null_created_guard_db58_test tests/db_null_created_guard_db58_test.c src/db/null_created_guard_db58.c -lsqlite3
/tmp/db_null_created_guard_db58_test
python3 tests/db58_doctor_null_created_cli.py
# db-59 null-default guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_null_default_guard_db59_test tests/db_null_default_guard_db59_test.c src/db/null_default_guard_db59.c -lsqlite3
/tmp/db_null_default_guard_db59_test
python3 tests/db59_doctor_null_default_cli.py
# db-60 null-reference guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_null_reference_guard_db60_test tests/db_null_reference_guard_db60_test.c src/db/null_reference_guard_db60.c -lsqlite3
/tmp/db_null_reference_guard_db60_test
python3 tests/db60_doctor_null_reference_cli.py
# db-61 c1-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_c1_text_guard_db61_test tests/db_c1_text_guard_db61_test.c src/db/c1_text_guard_db61.c -lsqlite3
/tmp/db_c1_text_guard_db61_test
python3 tests/db61_doctor_c1_text_cli.py
# db-62 bidi-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_bidi_text_guard_db62_test tests/db_bidi_text_guard_db62_test.c src/db/bidi_text_guard_db62.c -lsqlite3
/tmp/db_bidi_text_guard_db62_test
python3 tests/db62_doctor_bidi_text_cli.py
# db-63 tag-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_tag_text_guard_db63_test tests/db_tag_text_guard_db63_test.c src/db/tag_text_guard_db63.c -lsqlite3
/tmp/db_tag_text_guard_db63_test
python3 tests/db63_doctor_tag_text_cli.py
# db-64 noncharacter-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_noncharacter_text_guard_db64_test tests/db_noncharacter_text_guard_db64_test.c src/db/noncharacter_text_guard_db64.c -lsqlite3
/tmp/db_noncharacter_text_guard_db64_test
python3 tests/db64_doctor_noncharacter_text_cli.py
# db-65 private-use-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_private_use_text_guard_db65_test tests/db_private_use_text_guard_db65_test.c src/db/private_use_text_guard_db65.c -lsqlite3
/tmp/db_private_use_text_guard_db65_test
python3 tests/db65_doctor_private_use_text_cli.py
# db-66 zero-width-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_zero_width_text_guard_db66_test tests/db_zero_width_text_guard_db66_test.c src/db/zero_width_text_guard_db66.c -lsqlite3
/tmp/db_zero_width_text_guard_db66_test
python3 tests/db66_doctor_zero_width_text_cli.py
# db-67 separator-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_separator_text_guard_db67_test tests/db_separator_text_guard_db67_test.c src/db/separator_text_guard_db67.c -lsqlite3
/tmp/db_separator_text_guard_db67_test
python3 tests/db67_doctor_separator_text_cli.py
# db-69 replacement-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_replacement_text_guard_db69_test tests/db_replacement_text_guard_db69_test.c src/db/replacement_text_guard_db69.c -lsqlite3
/tmp/db_replacement_text_guard_db69_test
python3 tests/db69_doctor_replacement_text_cli.py
# db-71 invisible-operator-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_invisible_operator_text_guard_db71_test tests/db_invisible_operator_text_guard_db71_test.c src/db/invisible_operator_text_guard_db71.c -lsqlite3
/tmp/db_invisible_operator_text_guard_db71_test
python3 tests/db71_doctor_invisible_operator_text_cli.py
# db-72 deprecated-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_deprecated_format_text_guard_db72_test tests/db_deprecated_format_text_guard_db72_test.c src/db/deprecated_format_text_guard_db72.c -lsqlite3
/tmp/db_deprecated_format_text_guard_db72_test
python3 tests/db72_doctor_deprecated_format_text_cli.py
# db-73 object-replacement-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_object_replacement_text_guard_db73_test tests/db_object_replacement_text_guard_db73_test.c src/db/object_replacement_text_guard_db73.c -lsqlite3
/tmp/db_object_replacement_text_guard_db73_test
python3 tests/db73_doctor_object_replacement_text_cli.py
# db-74 soft-hyphen-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_soft_hyphen_text_guard_db74_test tests/db_soft_hyphen_text_guard_db74_test.c src/db/soft_hyphen_text_guard_db74.c -lsqlite3
/tmp/db_soft_hyphen_text_guard_db74_test
python3 tests/db74_doctor_soft_hyphen_text_cli.py
# db-75 grapheme-joiner-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_grapheme_joiner_text_guard_db75_test tests/db_grapheme_joiner_text_guard_db75_test.c src/db/grapheme_joiner_text_guard_db75.c -lsqlite3
/tmp/db_grapheme_joiner_text_guard_db75_test
python3 tests/db75_doctor_grapheme_joiner_text_cli.py
# db-79 specials-unassigned-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_specials_unassigned_text_guard_db79_test tests/db_specials_unassigned_text_guard_db79_test.c src/db/specials_unassigned_text_guard_db79.c -lsqlite3
/tmp/db_specials_unassigned_text_guard_db79_test
python3 tests/db79_doctor_specials_unassigned_text_cli.py
# db-80 unassigned-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_unassigned_format_text_guard_db80_test tests/db_unassigned_format_text_guard_db80_test.c src/db/unassigned_format_text_guard_db80.c -lsqlite3
/tmp/db_unassigned_format_text_guard_db80_test
python3 tests/db80_doctor_unassigned_format_text_cli.py
# db-81 shorthand-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_shorthand_format_text_guard_db81_test tests/db_shorthand_format_text_guard_db81_test.c src/db/shorthand_format_text_guard_db81.c -lsqlite3
/tmp/db_shorthand_format_text_guard_db81_test
python3 tests/db81_doctor_shorthand_format_text_cli.py
# db-82 musical-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_musical_format_text_guard_db82_test tests/db_musical_format_text_guard_db82_test.c src/db/musical_format_text_guard_db82.c -lsqlite3
/tmp/db_musical_format_text_guard_db82_test
python3 tests/db82_doctor_musical_format_text_cli.py
# db-84 egyptian-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_egyptian_format_text_guard_db84_test tests/db_egyptian_format_text_guard_db84_test.c src/db/egyptian_format_text_guard_db84.c -lsqlite3
/tmp/db_egyptian_format_text_guard_db84_test
python3 tests/db84_doctor_egyptian_format_text_cli.py
# db-87 mongolian-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_mongolian_format_text_guard_db87_test tests/db_mongolian_format_text_guard_db87_test.c src/db/mongolian_format_text_guard_db87.c -lsqlite3
/tmp/db_mongolian_format_text_guard_db87_test
python3 tests/db87_doctor_mongolian_format_text_cli.py
# db-89 arabic-format-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_arabic_format_text_guard_db89_test tests/db_arabic_format_text_guard_db89_test.c src/db/arabic_format_text_guard_db89.c -lsqlite3
/tmp/db_arabic_format_text_guard_db89_test
python3 tests/db89_doctor_arabic_format_text_cli.py
# db-90 arabic-currency-mark-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_arabic_currency_mark_text_guard_db90_test tests/db_arabic_currency_mark_text_guard_db90_test.c src/db/arabic_currency_mark_text_guard_db90.c -lsqlite3
/tmp/db_arabic_currency_mark_text_guard_db90_test
python3 tests/db90_doctor_arabic_currency_mark_text_cli.py
# db-91 arabic-end-of-ayah-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_arabic_end_of_ayah_text_guard_db91_test tests/db_arabic_end_of_ayah_text_guard_db91_test.c src/db/arabic_end_of_ayah_text_guard_db91.c -lsqlite3
/tmp/db_arabic_end_of_ayah_text_guard_db91_test
python3 tests/db91_doctor_arabic_end_of_ayah_text_cli.py
# db-95 syriac-abbreviation-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_syriac_abbreviation_text_guard_db95_test tests/db_syriac_abbreviation_text_guard_db95_test.c src/db/syriac_abbreviation_text_guard_db95.c -lsqlite3
/tmp/db_syriac_abbreviation_text_guard_db95_test
python3 tests/db95_doctor_syriac_abbreviation_text_cli.py
# db-99 brahmi-number-joiner-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_brahmi_number_joiner_text_guard_db99_test tests/db_brahmi_number_joiner_text_guard_db99_test.c src/db/brahmi_number_joiner_text_guard_db99.c -lsqlite3
/tmp/db_brahmi_number_joiner_text_guard_db99_test
python3 tests/db99_doctor_brahmi_number_joiner_text_cli.py
# db-103 braille-blank-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_braille_blank_text_guard_db103_test tests/db_braille_blank_text_guard_db103_test.c src/db/braille_blank_text_guard_db103.c -lsqlite3
/tmp/db_braille_blank_text_guard_db103_test
python3 tests/db103_doctor_braille_blank_text_cli.py
# db-105 arabic-end-text guard + doctor
cc -O2 -std=c11 -Wall -Wextra -o /tmp/db_arabic_end_text_guard_db105_test tests/db_arabic_end_text_guard_db105_test.c src/db/arabic_end_text_guard_db105.c -lsqlite3
/tmp/db_arabic_end_text_guard_db105_test
python3 tests/db105_doctor_arabic_end_text_cli.py

# torvalds supervisor crash-loop backoff guard
python3 tests/torvalds_supervisor_backoff.py
