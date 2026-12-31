#!/usr/bin/env python3
"""arch-16: header-size ratchet guard for src/**/*.h and
include/teamchat.h.

arch-15 pins every src/**/*.c module's size and named its
limit plainly: headers were not budgeted. A header is a
module's public surface; it can accrete declarations, macros
and inline logic line by line -- coupling every includer to
a growing interface, the god-module shape rebuilt in the
interface instead of the implementation -- while arch-14/15
stay green. Today include/teamchat.h (496 lines, the public
facade) is the one large header; every src/ header sits at
71 lines or under precisely because each declares one
concern.

The contract, machine-checked over every src/**/*.h header
plus include/**/*.h (today exactly include/teamchat.h, so a
new public header is caught too, not just a grown one):

* each header stays at or under a pinned line budget AND a
  pinned byte budget (bytes close the long-line stuffing
  evasion: declarations hidden in one giant line count);
* budgets are a ratchet, not a target: when a header shrinks
  well below its budget the guard fails until the budget is
  tightened in the same push, so headroom cannot quietly
  accumulate and then be spent on accretion;
* a new header with no budget entry fails, and a budgeted
  header that disappears fails, so the budget table always
  names exactly the header set (arch-06 already forces
  run.sh wiring; this forces the size decision);
* raising a budget is allowed only as a deliberate, named
  act: edit BUDGETS here and say why in the commit, in the
  same push that grows that header. Growing a header for
  its own concern (a new declaration for its module) is the
  expected reason; a second concern belongs in a new
  module's header, not in a raised budget. On a rebase over
  a peer push that grew a header, re-pin to the true merged
  size and name whose growth it is -- never loosen silently
  to get green.

Scope limit, named: this pins size only. What a header may
declare or include stays arch-02/04 (completeness),
arch-11 (include graph) and arch-12 (layer direction);
implementation size stays arch-14/15.

Synthetic negative controls run first, so a broken checker
cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# header -> (line budget, byte budget). Budgets are pinned
# at the sizes on main when this guard landed (34c38e9,
# api-13 HEAD-as-GET, on top of arch-15 435885a which named
# headers as its unbudgeted limit; db-14 raised
# include/teamchat.h 496/24611 -> 502/24903 for the
# negative_replies orphan-audit field + doc; api-15 grew
# src/api/allow_header.h 25/1277 -> 46/2339 for the
# full-list Allow declaration + doc and shrank
# src/api/options_method.h 41/1769 -> 25/1036 with its
# duplicate formatter declaration; db-15 raised
# include/teamchat.h 502/24903 -> 508/25212 for the
# future_replies orphan-audit field + doc, then
# 508/25212 -> 509/25257 naming the parent-exists
# disjoint-from-dangling rule; api-16 grew
# src/api/allow_header.h 46/2339 -> 59/2886 for the
# server-wide Allow declaration + doc and
# src/api/options_method.h 25/1036 -> 36/1508 for
# the asterisk-form declaration + doc; db-16 raised
# include/teamchat.h 509/25257 -> 510/25310 naming
# the later cross-room parent as cross-room only).
# security-16 (rebased over api-16/db-16) added
# src/security/body_framing.h (49/2274) for the
# body-framing refusal declaration + doc.
# api-17 added src/api/absolute_form_api17.h
# (39/1809) for the absolute-form declaration + doc.
# security-17 added
# src/security/reserved_confusable_security17.h
# (52/2439) for the confusable-name refusal
# declaration + doc.
# db-18 added src/db/trigger_guard.h (57/2457) for the
# trigger-guard declaration + doc.
# security-18 added
# src/security/fetch_site_security18.h (57/2463) for
# the Fetch-Metadata refusal declaration + doc.
# api-18 added src/api/content_encoding_api18.h
# (60/2510) for the content-coding declaration
# + doc.
# security-19 added
# src/security/fetch_mode_security19.h (58/2440)
# for the Fetch-Mode refusal declaration + doc.
# db-19 added src/db/extra_index_guard.h (63/2760) for
# the extra-index declaration + doc.
# api-19 added src/api/accept_api19.h (59/2329)
# for the Accept declaration + doc.
# db-20 added src/db/view_guard.h (50/2272) for the
# view-guard declaration + doc.
# security-20 added
# src/security/fetch_dest_security20.h (59/2428)
# for the Fetch-Dest refusal declaration + doc.
# api-20 added src/api/if_match_api20.h (57/2142)
# for the If-Match declaration + doc.
# db-21 added src/db/extra_table_guard.h (59/2661)
# for the extra-table declaration + doc.
# api-21 added src/api/if_none_match_api21.h
# (59/2225) for the If-None-Match declaration
# + doc.
# security-21 added
# src/security/fetch_user_security21.h (56/2286)
# for the Fetch-User refusal declaration + doc.
# db-22 added src/db/check_guard.h (65/2900) for
# the CHECK-constraint declaration + doc.
# api-22 added src/api/accept_encoding_api22.h
# (74/2780) for the Accept-Encoding declaration
# + doc.
# api-23 added src/api/accept_language_api23.h
# (79/2872) for the Accept-Language declaration
# + doc.
# security-23 added
# src/security/upgrade_insecure_requests_security23.h
# (64/2438) for the Upgrade-Insecure-Requests
# refusal declaration + doc.
# db-23 added src/db/generated_guard.h (74/3186)
# for the generated-column declaration + doc.
# api-24 added src/api/accept_charset_api24.h
# (77/2733) for the Accept-Charset declaration
# + doc.
# security-24 added
# src/security/sec_purpose_security24.h (68/2508)
# for the Sec-Purpose refusal declaration + doc;
# arch-26 pins it (rebased over design-30).
# db-24 added src/db/conflict_guard.h (82/3380)
# for the ON CONFLICT declaration + doc.
# security-25 added
# src/security/purpose_security25.h (67/2449)
# for the legacy Purpose refusal declaration
# + doc.
# db-25 added src/db/autoincrement_guard.h
# (78/3296) for the AUTOINCREMENT declaration
# + doc.
# api-25 added src/api/cache_control_api25.h
# (78/2628) for the Cache-Control declaration
# + doc.
# security-26 added
# src/security/x_moz_security26.h (67/2399)
# for the legacy X-Moz refusal declaration
# + doc.
# api-26 added
# src/api/if_unmodified_since_api26.h
# (74/2459) for the If-Unmodified-Since
# declaration + doc.
# db-26 added src/db/strict_guard.h (83/3278)
# for the STRICT declaration + doc.
# security-27 added
# src/security/x_purpose_security27.h (70/2585)
# for the legacy X-Purpose refusal declaration
# + doc.
# api-27 added
# src/api/content_digest_api27.h
# (67/2140) for the Content-Digest
# declaration + doc.
# db-27 added src/db/deferrable_guard.h
# (82/3295) for the DEFERRABLE
# declaration + doc.
# api-28 added
# src/api/prefer_api28.h
# (72/2216) for the Prefer
# declaration + doc.
# security-28 added
# src/security/method_override_security28.h
# (69/2352) for the
# X-HTTP-Method-Override refusal
# declaration + doc.
# db-28 added src/db/collate_guard_db28.h
# (81/3208) for the COLLATE
# declaration + doc.
# (81/3208) for the COLLATE declaration + doc
# (re-pinned by arch-30 on rebase).
# db-29 added src/db/without_rowid_guard_db29.h
# (85/3471) for the WITHOUT ROWID
# declaration + doc.
# security-29 added
# src/security/connection_security29.h
# (75/2592) for the Connection token
# refusal declaration + doc.
# security-30 added
# src/security/proxy_connection_security30.h
# (65/2338) for the Proxy-Connection
# refusal declaration + doc.
# api-29 added
# src/api/if_modified_since_api29.h
# (86/2881) for the If-Modified-Since
# declaration + doc.
# api-30 added src/api/range_api30.h
# (83/2950) for the Range declaration
# + doc.
# db-30 added src/db/partial_index_guard_db30.h
# (87/3401) for the partial-index
# declaration + doc.
# api-31 added src/api/trailer_api31.h
# (81/2699) for the Trailer declaration
# + doc; security-31 added
# src/security/keep_alive_security31.h
# (62/2210) for the Keep-Alive
# declaration + doc, pinned by api-31.
# api-32 added src/api/upgrade_api32.h
# (82/2701) for the Upgrade declaration
# + doc.
# db-32 added src/db/desc_index_guard_db32.h
# (89/3424) for the DESC-index
# declaration + doc.
# security-32 added
# src/security/proxy_authorization_security32.h
# (66/2267) for the Proxy-Authorization
# db-33 fix added src/db/auto_vacuum_guard_db33.h
# (72/2610) for the auto-vacuum
# declaration + doc.
# api-33 added
# src/api/want_content_digest_api33.h
# (88/2869) for the Want-Content-Digest
# declaration + doc.
# security-33 added
# src/security/set_cookie_security33.h
# (70/2356) for the Set-Cookie
# declaration + doc.
# db-34 added src/db/encoding_guard_db34.h
# (69/2481) for the encoding
# declaration + doc.
# db-34 re-pin added src/api/sec_websocket_key_api34.h
# (90/3000): api-34 module landed
# without a size budget and blocked CI
# for every later push.
# security-34 added
# src/security/www_authenticate_security34.h
# (72/2473) for the WWW-Authenticate
# db-35 added
# src/db/application_id_guard_db35.h
# (68/2361) for the application-id
# api-35 added src/api/sec_websocket_version_api35.h
# (97/2998) for the Sec-WebSocket-Version
# declaration + doc.
# db-36 added
# src/db/page_size_guard_db36.h
# (67/2294) for the page-size
# declaration + doc.
# api-36 added src/api/sec_websocket_protocol_api36.h
# (101/3092) for the Sec-WebSocket-Protocol
# declaration + doc.
# security-35 added
# src/security/proxy_authenticate_security35.h
# (75/2626) for the Proxy-Authenticate
# declaration + doc (rebased over peers).
# security-36 added
# src/security/via_security36.h
# (73/2303) for the Via
# declaration + doc (rebased over peers).
# api-37 added src/api/sec_websocket_extensions_api37.h
# (106/3227) for the Sec-WebSocket-Extensions
# declaration + doc.
# db-37 added
# src/db/default_cache_size_guard_db37.h
# (70/2548) for the default-cache-size
# declaration + doc (rebased over peers).
# security-37 added
# src/security/proxy_security37.h
# (80/2507) for the Proxy
# api-38 added src/api/sec_websocket_accept_api38.h
# (105/3154) for the Sec-WebSocket-Accept
# declaration + doc.
# db-38 added
# src/db/schema_format_guard_db38.h
# (80/2733) for the schema-format
# declaration + doc (rebased over peers).
# api-39 added src/api/early_data_api39.h
# (93/2764) for the Early-Data
# db-39 added
# src/db/reserved_header_guard_db39.h
# (79/2709) for the reserved-header
# declaration + doc.
# security-38 added
# src/security/x_original_url_security38.h
# (86/2582) for the X-Original-URL
# declaration + doc.
# security-39 added
# src/security/x_rewrite_url_security39.h
# (87/2607) for the X-Rewrite-URL
# db-40 added
# src/db/reserved_space_guard_db40.h
# (81/2591) for the reserved-space
# declaration + doc.
# api-40 added src/api/signature_input_api40.h
# (96/2837) for the Signature-Input
# declaration + doc.
# api-41 added src/api/te_api41.h
# (104/3023) for the TE
# security-40 added
# src/security/x_remote_user_security40.h
# (93/2776) for the X-Remote-User
# declaration + doc.
# db-41 added
# src/db/incremental_vacuum_guard_db41.h
# (92/2927) for the incremental-vacuum
# declaration + doc.
# security-41 added
# src/security/x_forwarded_user_security41.h
# (99/2945) for the X-Forwarded-User
# declaration + doc.
# db-42 added
# src/db/stat_table_guard_db42.h
# (86/2668) for the stat-table
# declaration + doc.
# api-42 added src/api/signature_api42.h
# (99/2842) for the Signature
# declaration + doc.
# security-42 added
# src/security/remote_user_security42.h
# (103/2872) for the Remote-User
# declaration + doc.
# api-43 added src/api/repr_digest_api43.h
# (56/1616) for the Repr-Digest
# declaration + doc.
# db-43 added
# src/db/index_collate_guard_db43.h
# (127/4038) for the index-collate
# declaration + doc.
# security-43 added
# src/security/remote_groups_security43.h
# (104/2941) for the Remote-Groups
# api-44 added
# src/api/want_repr_digest_api44.h
# (69/2190) for the Want-Repr-Digest
# db-44 added
# src/db/pk_desc_guard_db44.h
# (124/3838) for the pk-desc
# declaration + doc.
# security-44 added
# src/security/x_forwarded_email_security44.h
# (117/3465) for the X-Forwarded-Email
# declaration + doc.
# api-45 added
# src/api/http2_settings_api45.h
# (66/2066) for the HTTP2-Settings
# declaration + doc.
# db-45 added
# src/db/extra_notnull_guard_db45.h
# (123/3872) for the extra-notnull
# declaration + doc.
# db-46 added
# src/db/extra_default_guard_db46.h
# (121/3823) for the extra-default
# declaration + doc.
# api-46 added
# src/api/content_md5_api46.h
# (65/2005) for the Content-MD5
# declaration + doc.
# security-45 added src/security/x_forwarded_groups_security45.h
# (119/3559) for the X-Forwarded-Groups
# declaration + doc.
# security-46 added src/security/x_auth_request_user_security46.h
# (123/3789) for the X-Auth-Request-User
# declaration + doc.
# db-47 added
# src/db/nonpositive_id_guard_db47.h
# (106/3294) for the nonpositive-id
# declaration + doc.
# db-48 added
# src/db/text_storage_guard_db48.h
# (112/3522) for the text-storage
# declaration + doc.
# db-49 added
# src/db/empty_payload_guard_db49.h
# (106/3272) for the empty-payload
# declaration + doc.
# db-50 added
# src/db/utf8_text_guard_db50.h
# (117/3426) for the utf8-text
# declaration + doc.
# db-51 added
# src/db/nul_text_guard_db51.h
# (114/3256) for the nul-text
# declaration + doc.
# db-52 added
# src/db/control_text_guard_db52.h
# (116/3375) for the control-text
# declaration + doc.
# db-53 added
# src/db/created_stamp_guard_db53.h
# (113/3391) for the created-stamp
# declaration + doc.
# db-54 added
# src/db/task_status_guard_db54.h
# (107/3338) for the task-status
# declaration + doc.
# db-55 added
# src/db/future_created_guard_db55.h
# (112/3368) for the
# future-created declaration + doc.
# db-56 added
# src/db/created_order_guard_db56.h
# (119/3577) for the
# created-order declaration + doc.
# db-57 added
# src/db/created_parent_guard_db57.h
# (131/4016) for the
# created-parent declaration + doc.
# db-58 added
# src/db/null_created_guard_db58.h
# (110/3182) for the
# null-created declaration + doc.
# db-59 added
# src/db/null_default_guard_db59.h
# (119/3413) for the
# null-default declaration + doc.
# db-59 fix shrank
# src/db/null_default_guard_db59.h
# to (112/3152) rescoping to
# tasks.status only.
# db-60 added
# src/db/null_reference_guard_db60.h
# (110/3197) for the
# null-reference declaration + doc.
# db-61 added
# src/db/c1_text_guard_db61.h
# (119/3562) for the c1-text
# declaration + doc.
# db-62 added
# src/db/bidi_text_guard_db62.h
# (121/3692) for the bidi-text
# declaration + doc.
# db-63 added
# src/db/tag_text_guard_db63.h
# (124/3648) for the tag-text
# declaration + doc.
# db-64 added
# src/db/noncharacter_text_guard_db64.h
# (138/4198) for the
# noncharacter-text declaration
# + doc.
# db-65 added
# src/db/private_use_text_guard_db65.h
# (145/4426) for the
# private-use-text declaration
# + doc.
# db-66 added
# src/db/zero_width_text_guard_db66.h
# (147/4472) for the
# zero-width-text declaration
# + doc.
# db-67 added
# src/db/separator_text_guard_db67.h
# (140/4174) for the
# separator-text declaration
# + doc.
# db-69 added
# src/db/replacement_text_guard_db69.h
# (139/4004) for the
# replacement-text declaration
# + doc.
# db-71 added
# src/db/invisible_operator_text_guard_db71.h
# (155/4522) for the
# invisible-operator-text declaration
# + doc.
# db-72 added
# src/db/deprecated_format_text_guard_db72.h
# (154/4488) for the
# deprecated-format-text declaration
# + doc.
# db-73 added
# src/db/object_replacement_text_guard_db73.h
# (155/4579) for the
# object-replacement-text declaration
# + doc.
# db-74 added
# src/db/soft_hyphen_text_guard_db74.h
# (159/4494) for the
# soft-hyphen-text declaration
# + doc.
# db-75 added
# src/db/grapheme_joiner_text_guard_db75.h
# (161/4554) for the
# grapheme-joiner-text declaration
# + doc.
# db-79 added
# src/db/specials_unassigned_text_guard_db79.h
# (152/4452) for the
# specials-unassigned-text declaration
# + doc.
# db-80 added
# src/db/unassigned_format_text_guard_db80.h
# (163/4667) for the
# unassigned-format-text declaration
# + doc.
# db-81 added
# src/db/shorthand_format_text_guard_db81.h
# (167/4707) for the
# shorthand-format-text declaration
# + doc.
# db-82 added
# src/db/musical_format_text_guard_db82.h
# (169/4716) for the
# musical-format-text declaration
# + doc.
# db-84 added
# src/db/egyptian_format_text_guard_db84.h
# (175/4894) for the
# egyptian-format-text declaration
# + doc.
# db-87 added
# src/db/mongolian_format_text_guard_db87.h
# (177/4949) for the
# mongolian-format-text declaration
# + doc.
# db-89 added
# src/db/arabic_format_text_guard_db89.h
# (179/4904) for the
# arabic-format-text declaration
# + doc.
# db-90 added
# src/db/arabic_currency_mark_
# text_guard_db90.h
# (180/5046) for the
# arabic-currency-mark-text
# declaration + doc.
# Raising any entry needs a named reason in the same commit.
# api-47 added
# src/api/want_digest_api47.h
# (71/2115) for the Want-Digest
# declaration + doc.
# api-48 added
# src/api/a_im_api48.h
# (67/2006) for the A-IM
# declaration + doc.
# security-47 added src/security/x_auth_request_email_security47.h
# (131/4009) for the X-Auth-Request-Email
# declaration + doc.
# security-48 added src/security/x_auth_request_groups_security48.h
# (127/4078) for the X-Auth-Request-Groups
# security-49 added
# src/security/x_auth_request_preferred_username_security49.h
# (130/3969) for the
# X-Auth-Request-Preferred-Username
# declaration + doc.
# api-49 added
# src/api/delta_base_api49.h
# (66/1903) for the Delta-Base
# declaration + doc.
# api-50 added
# src/api/lock_token_api50.h
# (63/1846) for the Lock-Token
# declaration + doc.
# security-50 added
# src/security/x_auth_request_access_token_security50.h
# (134/4136) for the
# X-Auth-Request-Access-Token
# api-51 added
# src/api/depth_api51.h
# (59/1720) for the Depth
# declaration + doc.
# api-52 added
# src/api/timeout_api52.h
# (63/1819) for the Timeout
# declaration + doc.
# security-51 added
# src/security/x_auth_request_id_token_security51.h
# (142/4257) for the
# X-Auth-Request-Id-Token
# declaration + doc.
# security-52 added
# src/security/x_forwarded_preferred_username_security52.h
# (127/3935) for the
# X-Forwarded-Preferred-Username
# declaration + doc.
# api-53 added
# src/api/if_api53.h
# (59/1729) for the If
# declaration + doc.
# api-54 added
# src/api/overwrite_api54.h
# (58/1678) for the Overwrite
# declaration + doc.
# security-53 added
# src/security/remote_email_security53.h
# (119/3444) for the Remote-Email
# declaration + doc.
# security-54 added
# src/security/remote_name_security54.h
# (130/3531) for the Remote-Name
# declaration + doc.
# api-55 added
# src/api/destination_api55.h
# (59/1742) for the Destination
# declaration + doc.
# api-56 added
# src/api/apply_to_redirect_ref_api56.h
# (62/1860) for the Apply-To-
# Redirect-Ref declaration + doc.
# security-55 added
# src/security/x_forwarded_name_security55.h
# (131/3596) for the
# X-Forwarded-Name declaration
# + doc.
# db-91 added
# src/db/arabic_end_of_ayah_
# text_guard_db91.h for the
# arabic-end-of-ayah-text
# declaration + doc.
# db-95 added
# src/db/syriac_abbreviation_
# text_guard_db95.h
# (182/5083) for the syriac-
# abbreviation-text
# declaration + doc.
# db-99 added
# src/db/brahmi_number_joiner_
# text_guard_db99.h
# (183/5129) for the brahmi-
# number-joiner-text
# declaration + doc.
# db-103 added
# src/db/braille_blank_
# text_guard_db103.h
# (184/5019) for the braille-
# blank-text
# declaration + doc.
# db-105 added
# src/db/arabic_end_
# text_guard_db105.h
# (187/5048) for the arabic-
# end-text
# declaration + doc.
# security-56 added
# src/security/x_forwarded_roles_security56.h
# (125/3619) for the
# X-Forwarded-Roles declaration
# + doc.
# api-57 added
# src/api/position_api57.h
# (64/1856) for the Position
# declaration + doc.
# security-57 added
# src/security/x_forwarded_access_token_security57.h
# (141/4176) for the
# X-Forwarded-Access-Token
# declaration + doc.
# api-58 added
# src/api/ordering_type_api58.h
# (63/1844) for the Ordering-
# Type declaration + doc.
# security-58 added
# src/security/x_forwarded_id_token_security58.h
# (147/4330) for the
# X-Forwarded-Id-Token
# declaration + doc.
# api-59 added
# src/api/schedule_reply_api59.h
# (63/1898) for the Schedule-
# Reply declaration + doc.
# api-60 added
# src/api/if_schedule_tag_match_api60.h
# (63/1914) for the If-Schedule-
# Tag-Match declaration + doc.
# security-59 added
# src/security/x_forwarded_subject_security59.h
# (153/4389) for the
# X-Forwarded-Subject
# declaration + doc.
# api-61 added
# src/api/schedule_tag_api61.h
# (60/1772) for the Schedule-
# Tag declaration + doc.
# security-60 added
# src/security/x_authentik_username_security60.h
# (147/4350) for the
# X-Authentik-Username
# declaration + doc.
# security-61 added
# src/security/x_authentik_email_security61.h
# (150/4427) for the
# X-Authentik-Email
# declaration + doc.
# api-62 added
# src/api/caldav_timezones_api62.h
# (60/1829) for the CalDAV-
# Timezones declaration + doc.
# security-62 added
# src/security/x_authentik_groups_security62.h
# (158/4337) for the
# X-Authentik-Groups
# declaration + doc.
# api-63 added
# src/api/brief_api63.h
# (59/1725) for the Brief
# declaration + doc.
# security-63 added
# src/security/x_authentik_uid_security63.h
# (170/4327) for the
# X-Authentik-Uid
# declaration + doc.
# api-64 added
# src/api/originator_api64.h
# (62/1818) for the Originator
# declaration + doc.
# security-64 added
# src/security/x_authentik_jwt_security64.h
# (174/4484) for the
# X-Authentik-Jwt
# declaration + doc.
# security-65 added
# src/security/x_authentik_name_security65.h
# (183/4590) for the
# X-Authentik-Name
# declaration + doc.
BUDGETS = {
    "include/teamchat.h": (510, 25310),
    "src/api/sec_websocket_key_api34.h": (90, 3000),
    "src/api/sec_websocket_version_api35.h": (97, 2998),
    "src/api/sec_websocket_protocol_api36.h": (101, 3092),
    "src/api/sec_websocket_extensions_api37.h": (106, 3227),
    "src/api/sec_websocket_accept_api38.h": (105, 3154),
    "src/api/early_data_api39.h": (93, 2764),
    "src/api/signature_input_api40.h": (96, 2837),
    "src/api/te_api41.h": (104, 3023),
    "src/api/signature_api42.h": (99, 2842),
    "src/api/repr_digest_api43.h": (56, 1616),
    "src/api/want_repr_digest_api44.h": (69, 2190),
    "src/api/http2_settings_api45.h": (66, 2066),
    "src/api/content_md5_api46.h": (65, 2005),
    "src/api/want_digest_api47.h": (71, 2115),
    "src/api/a_im_api48.h": (67, 2006),
    "src/api/delta_base_api49.h": (66, 1903),
    "src/api/lock_token_api50.h": (63, 1846),
    "src/api/depth_api51.h": (59, 1720),
    "src/api/timeout_api52.h": (63, 1819),
    "src/api/if_api53.h": (59, 1729),
    "src/api/overwrite_api54.h": (58, 1678),
    "src/api/destination_api55.h": (59, 1742),
    "src/api/apply_to_redirect_ref_api56.h": (62, 1860),
    "src/api/position_api57.h": (64, 1856),
    "src/api/ordering_type_api58.h": (63, 1844),
    "src/api/schedule_reply_api59.h": (63, 1898),
    "src/api/if_schedule_tag_match_api60.h": (63, 1914),
    "src/api/schedule_tag_api61.h": (60, 1772),
    "src/api/caldav_timezones_api62.h": (60, 1829),
    "src/api/brief_api63.h": (59, 1725),
    "src/api/originator_api64.h": (62, 1818),
    "src/api/absolute_form_api17.h": (39, 1809),
    "src/api/accept_api19.h": (59, 2329),
    "src/api/accept_encoding_api22.h": (74, 2780),
    "src/api/accept_charset_api24.h": (77, 2733),
    "src/api/accept_language_api23.h": (79, 2872),
    "src/api/allow_header.h": (59, 2886),
    "src/api/cache_control_api25.h": (78, 2628),
    "src/api/content_digest_api27.h": (67, 2140),
    "src/api/content_encoding_api18.h": (60, 2510),
    "src/api/content_type.h": (38, 1833),
    "src/api/date_header.h": (27, 1278),
    "src/api/form.h": (51, 2447),
    "src/api/format.h": (28, 1504),
    "src/api/head_method.h": (31, 1357),
    "src/api/if_match_api20.h": (57, 2142),
    "src/api/if_modified_since_api29.h": (86, 2881),
    "src/api/if_none_match_api21.h": (59, 2225),
    "src/api/if_unmodified_since_api26.h": (74, 2459),
    "src/api/id_parse.h": (22, 1117),
    "src/api/message_time.h": (42, 1941),
    "src/api/options_method.h": (36, 1508),
    "src/api/pagination.h": (43, 1815),
    "src/api/post_content_type.h": (54, 2445),
    "src/api/prefer_api28.h": (72, 2216),
    "src/api/range_api30.h": (83, 2950),
    "src/api/room_name.h": (33, 1648),
    "src/api/room_param.h": (32, 1635),
    "src/api/status_reason.h": (23, 1165),
    "src/api/trailer_api31.h": (81, 2699),
    "src/api/upgrade_api32.h": (82, 2701),
    "src/api/want_content_digest_api33.h": (88, 2869),
    "src/api/wait_params.h": (36, 1582),
    "src/core/core.h": (31, 1707),
    "src/db/application_id_guard_db35.h": (68, 2361),
    "src/db/autoincrement_guard.h": (78, 3296),
    "src/db/backup.h": (36, 1714),
    "src/db/check_guard.h": (65, 2900),
    "src/db/collate_guard_db28.h": (81, 3208),
    "src/db/without_rowid_guard_db29.h": (85, 3471),
    "src/db/conflict_guard.h": (82, 3380),
    "src/db/db.h": (21, 1047),
    "src/db/extra_index_guard.h": (63, 2760),
    "src/db/extra_table_guard.h": (59, 2661),
    "src/db/deferrable_guard.h": (82, 3295),
    "src/db/default_guard.h": (53, 2379),
    "src/db/fk_guard.h": (53, 2324),
    "src/db/generated_guard.h": (74, 3186),
    "src/db/health.h": (43, 1780),
    "src/db/index_guard.h": (45, 1958),
    "src/db/notnull_guard.h": (56, 2525),
    "src/db/desc_index_guard_db32.h": (89, 3424),
    "src/db/auto_vacuum_guard_db33.h": (72, 2610),
    "src/db/encoding_guard_db34.h": (69, 2481),
    "src/db/partial_index_guard_db30.h": (87, 3401),
    "src/db/page_size_guard_db36.h": (67, 2294),
    "src/db/default_cache_size_guard_db37.h": (70, 2548),
    "src/db/schema_format_guard_db38.h": (80, 2733),
    "src/db/reserved_header_guard_db39.h": (79, 2709),
    "src/db/reserved_space_guard_db40.h": (81, 2591),
    "src/db/incremental_vacuum_guard_db41.h": (92, 2927),
    "src/db/stat_table_guard_db42.h": (86, 2668),
    "src/db/index_collate_guard_db43.h": (127, 4038),
    "src/db/pk_desc_guard_db44.h": (124, 3838),
    "src/db/extra_notnull_guard_db45.h": (123, 3872),
    "src/db/extra_default_guard_db46.h": (121, 3823),
    "src/db/nonpositive_id_guard_db47.h": (106, 3294),
    "src/db/text_storage_guard_db48.h": (112, 3522),
    "src/db/empty_payload_guard_db49.h": (106, 3272),
    "src/db/utf8_text_guard_db50.h": (117, 3426),
    "src/db/nul_text_guard_db51.h": (114, 3256),
    "src/db/control_text_guard_db52.h": (116, 3375),
    "src/db/created_stamp_guard_db53.h": (113, 3391),
    "src/db/task_status_guard_db54.h": (107, 3338),
    "src/db/future_created_guard_db55.h": (112, 3368),
    "src/db/created_order_guard_db56.h": (119, 3577),
    "src/db/created_parent_guard_db57.h": (131, 4016),
    "src/db/null_created_guard_db58.h": (110, 3182),
    "src/db/null_default_guard_db59.h": (112, 3152),
    "src/db/null_reference_guard_db60.h": (110, 3197),
    "src/db/c1_text_guard_db61.h": (119, 3562),
    "src/db/bidi_text_guard_db62.h": (121, 3692),
    "src/db/tag_text_guard_db63.h": (124, 3648),
    "src/db/noncharacter_text_guard_db64.h": (138, 4198),
    "src/db/private_use_text_guard_db65.h": (145, 4426),
    "src/db/zero_width_text_guard_db66.h": (147, 4472),
    "src/db/separator_text_guard_db67.h": (140, 4174),
    "src/db/replacement_text_guard_db69.h": (139, 4004),
    "src/db/invisible_operator_text_guard_db71.h": (155, 4522),
    "src/db/deprecated_format_text_guard_db72.h": (154, 4488),
    "src/db/object_replacement_text_guard_db73.h": (155, 4579),
    "src/db/soft_hyphen_text_guard_db74.h": (159, 4494),
    "src/db/grapheme_joiner_text_guard_db75.h": (161, 4554),
    "src/db/specials_unassigned_text_guard_db79.h": (152, 4452),
    "src/db/unassigned_format_text_guard_db80.h": (163, 4667),
    "src/db/shorthand_format_text_guard_db81.h": (167, 4707),
    "src/db/musical_format_text_guard_db82.h": (169, 4716),
    "src/db/egyptian_format_text_guard_db84.h": (175, 4894),
    "src/db/mongolian_format_text_guard_db87.h": (177, 4949),
    "src/db/arabic_format_text_guard_db89.h": (179, 4904),
    "src/db/arabic_currency_mark_text_guard_db90.h": (180, 5046),
    "src/db/arabic_end_of_ayah_text_guard_db91.h": (181, 5016),
    "src/db/syriac_abbreviation_text_guard_db95.h": (182, 5083),
    "src/db/brahmi_number_joiner_text_guard_db99.h": (183, 5129),
    "src/db/braille_blank_text_guard_db103.h": (184, 5019),
    "src/db/arabic_end_text_guard_db105.h": (187, 5048),
    "src/db/pragma_guard.h": (55, 2354),
    "src/db/strict_guard.h": (83, 3278),
    "src/db/table_guard.h": (48, 2115),
    "src/db/trigger_guard.h": (57, 2457),
    "src/db/txn.h": (45, 1928),
    "src/db/unique_guard.h": (54, 2535),
    "src/db/view_guard.h": (50, 2272),
    "src/loss/loss.h": (21, 1083),
    "src/security/body_framing.h": (49, 2274),
    "src/security/consttime.h": (27, 1354),
    "src/security/content_length.h": (39, 1840),
    "src/security/escape.h": (32, 1428),
    "src/security/escape_js.h": (23, 1175),
    "src/security/expect_header.h": (66, 3089),
    "src/security/fetch_dest_security20.h": (59, 2428),
    "src/security/fetch_mode_security19.h": (58, 2440),
    "src/security/fetch_site_security18.h": (57, 2463),
    "src/security/fetch_user_security21.h": (56, 2286),
    "src/security/header_bytes.h": (45, 2194),
    "src/security/header_field_line.h": (47, 2337),
    "src/security/header_fold.h": (40, 1939),
    "src/security/header_name_pad.h": (46, 2269),
    "src/security/header_name_token.h": (51, 2568),
    "src/security/host_header.h": (59, 2922),
    "src/security/origin_guard.h": (58, 2656),
    "src/security/purpose_security25.h": (67, 2449),
    "src/security/x_moz_security26.h": (67, 2399),
    "src/security/x_purpose_security27.h": (70, 2585),
    "src/security/method_override_security28.h": (69, 2352),
    "src/security/connection_security29.h": (75, 2592),
    "src/security/proxy_connection_security30.h": (65, 2338),
    "src/security/keep_alive_security31.h": (62, 2210),
    "src/security/proxy_authorization_security32.h": (66, 2267),
    "src/security/owner_token.h": (57, 2743),
    "src/security/reply_integrity.h": (38, 1956),
    "src/security/request_line.h": (62, 2970),
    "src/security/reserved_confusable_security17.h": (52, 2439),
    "src/security/route_guard.h": (39, 1912),
    "src/security/sec_purpose_security24.h": (68, 2508),
    "src/security/security.h": (71, 3267),
    "src/security/set_cookie_security33.h": (70, 2356),
    "src/security/www_authenticate_security34.h": (72, 2473),
    "src/security/proxy_authenticate_security35.h": (75, 2626),
    "src/security/via_security36.h": (73, 2303),
    "src/security/proxy_security37.h": (80, 2507),
    "src/security/x_original_url_security38.h": (86, 2582),
    "src/security/x_rewrite_url_security39.h": (87, 2607),
    "src/security/x_remote_user_security40.h": (93, 2776),
    "src/security/x_forwarded_user_security41.h": (99, 2945),
    "src/security/remote_user_security42.h": (103, 2872),
    "src/security/remote_groups_security43.h": (104, 2941),
    "src/security/x_forwarded_email_security44.h": (117, 3465),
    "src/security/x_forwarded_groups_security45.h": (119, 3559),
    "src/security/x_auth_request_user_security46.h": (123, 3789),
    "src/security/x_auth_request_email_security47.h": (131, 4009),
    "src/security/x_auth_request_groups_security48.h": (127, 4078),
    "src/security/x_auth_request_preferred_username_security49.h": (130, 3969),
    "src/security/x_auth_request_access_token_security50.h": (134, 4136),
    "src/security/x_auth_request_id_token_security51.h": (142, 4257),
    "src/security/x_forwarded_preferred_username_security52.h": (127, 3935),
    "src/security/remote_email_security53.h": (119, 3444),
    "src/security/remote_name_security54.h": (130, 3531),
    "src/security/x_forwarded_name_security55.h": (131, 3596),
    "src/security/x_forwarded_roles_security56.h": (125, 3619),
    "src/security/x_forwarded_access_token_security57.h": (141, 4176),
    "src/security/x_forwarded_id_token_security58.h": (147, 4330),
    "src/security/x_forwarded_subject_security59.h": (153, 4389),
    "src/security/x_authentik_username_security60.h": (147, 4350),
    "src/security/x_authentik_email_security61.h": (150, 4427),
    "src/security/x_authentik_groups_security62.h": (158, 4337),
    "src/security/x_authentik_uid_security63.h": (170, 4327),
    "src/security/x_authentik_jwt_security64.h": (174, 4484),
    "src/security/x_authentik_name_security65.h": (183, 4590),
    "src/security/transfer_encoding.h": (37, 1800),
    "src/security/upgrade_insecure_requests_security23.h": (64, 2438),
}

# How far a header may shrink below budget before the budget
# must be tightened in the same push (the ratchet tooth).
# Tighter than arch-15's module slack: headers are smaller,
# so a smaller shrink is already real headroom.
LINE_SLACK = 6
BYTE_SLACK = 384

# Floor below today's 46 headers, so a collapsed glob cannot
# pass vacuously even if the budget table were gutted with it.
MIN_HEADERS = 42


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(headers, budgets, min_headers=0):
    """headers: {path: bytes}; budgets as BUDGETS.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(headers) < min_headers:
        problems.append(
            "only %d headers found (floor %d); glob or "
            "tree collapsed" % (len(headers), min_headers)
        )
    for path in sorted(set(headers) - set(budgets)):
        problems.append(
            "%s: new header with no size budget -- add a "
            "BUDGETS entry in "
            "tests/arch16_header_size_ratchet_guard.py in this "
            "push, sized to its one concern" % path
        )
    for path in sorted(set(budgets) - set(headers)):
        problems.append(
            "%s: budgeted header missing -- remove its BUDGETS "
            "entry in this push if the header is gone" % path
        )
    for path in sorted(set(headers) & set(budgets)):
        line_budget, byte_budget = budgets[path]
        data = headers[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty header" % path)
            continue
        if lines > line_budget:
            problems.append(
                "%s: %d lines over budget %d -- split the new "
                "concern into its own module header, or raise "
                "the budget in "
                "tests/arch16_header_size_ratchet_guard.py with "
                "a named reason in this commit"
                % (path, lines, line_budget)
            )
        if nbytes > byte_budget:
            problems.append(
                "%s: %d bytes over budget %d -- split the new "
                "concern into its own module header, or raise "
                "the budget in "
                "tests/arch16_header_size_ratchet_guard.py with "
                "a named reason in this commit"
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
    budgets = {"src/a.h": (10, 100), "include/teamchat.h": (10, 100)}
    good_a = b"x\n" * 10
    good = {"src/a.h": good_a, "include/teamchat.h": good_a}
    cases = [
        ("positive", good, budgets, 0, False),
        ("over line budget",
         {"src/a.h": good_a + b"y\n", "include/teamchat.h": good_a},
         budgets, 0, True),
        ("over byte budget (long-line stuffing)",
         {"src/a.h": b"z" * 200 + b"\n" + b"x\n" * 9,
          "include/teamchat.h": good_a},
         budgets, 0, True),
        ("new header without budget",
         {"src/a.h": good_a, "include/teamchat.h": good_a,
          "src/b.h": good_a},
         budgets, 0, True),
        ("budgeted header missing",
         {"src/a.h": good_a},
         budgets, 0, True),
        ("empty header",
         {"src/a.h": b"", "include/teamchat.h": good_a},
         budgets, 0, True),
        ("stale budget slack (ratchet tooth)",
         good,
         {"src/a.h": (100, 10000), "include/teamchat.h": (10, 100)},
         0, True),
        ("header floor",
         good, budgets, 99, True),
    ]
    failures = []
    for name, headers, case_budgets, floor, expect in cases:
        problems = check(headers, case_budgets, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s" % (name, problems)
            )
    return failures


def main():
    failures = synthetic_controls()
    headers = {}
    for pattern in ("src/**/*.h", "include/**/*.h"):
        for path in sorted(ROOT.glob(pattern)):
            headers[path.relative_to(ROOT).as_posix()] = \
                path.read_bytes()
    failures.extend(check(headers, BUDGETS, MIN_HEADERS))
    if failures:
        for failure in failures:
            print("arch16-header-size-ratchet FAIL: %s" % failure)
        return 1
    largest = max(headers, key=lambda p: line_count(headers[p]))
    print("arch16-header-size-ratchet-ok (%d headers, largest "
          "%s %d/%d lines)"
          % (len(headers), largest, line_count(headers[largest]),
             BUDGETS[largest][0]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
