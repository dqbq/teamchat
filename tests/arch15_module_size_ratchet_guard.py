#!/usr/bin/env python3
"""arch-15: module-size ratchet guard for src/**/*.c.

arch-14 pins the two entry TUs thin, arch-11/12 pin the include
graph and layer direction, and arch-13 pins link closure, but
none of them pins the size of a src/ module itself. A module can
accrete line by line into a god-module -- the single-file shape
the library/module split exists to prevent, rebuilt inside src/
-- while every existing guard stays green. Today the facade
src/core/teamchat.c (867 lines) and src/db/db.c (380) are the
two large modules; the rest sit under 200 lines precisely
because each owns one concern.

The contract, machine-checked over every src/**/*.c module:

* each module stays at or under a pinned line budget AND a
  pinned byte budget (bytes close the long-line stuffing
  evasion: logic hidden in one giant line still counts);
* budgets are a ratchet, not a target: when a module shrinks
  well below its budget the guard fails until the budget is
  tightened in the same push, so headroom cannot quietly
  accumulate and then be spent on accretion;
* a new src/**/*.c module with no budget entry fails, and a
  budgeted module that disappears fails, so the budget table
  always names exactly the module set (arch-06 already forces
  run.sh wiring; this forces the size decision);
* raising a budget is allowed only as a deliberate, named act:
  edit BUDGETS here and say why in the commit, in the same push
  that grows that module. Growing a module for its own concern
  is the expected reason; a second concern belongs in a new
  module, not in a raised budget. On a rebase over a peer push
  that grew a module, re-pin to the true merged size and name
  whose growth it is -- never loosen silently to get green.

Scope limit, named: headers (src/**/*.h, include/teamchat.h)
are not budgeted here; header-only accretion is a separate
facet. Entries stay arch-14's.

Synthetic negative controls run first, so a broken checker
cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# module -> (line budget, byte budget). Budgets are pinned at
# the sizes on main when this guard landed (03fc559, db-12;
# rebased over security-13 837a12a, whose COOP/CORP header
# lines grew src/security/security.c 110/4521 -> 117/4864,
# and db-13 6f1e55e, whose self-reply orphan audit grew the
# facade src/core/teamchat.c 856/35696 -> 867/36209, both
# re-pinned to the true merged sizes; ui-13 21a292c touched
# no src/**/*.c module; db-14 raised the facade
# src/core/teamchat.c 867/36209 -> 875/36662 for its
# negative-reply orphan audit, same concern; api-15 grew
# src/api/allow_header.c 39/1189 -> 67/1978 for the full
# Allow method list (one truth for 405 + OPTIONS) and
# shrank src/api/options_method.c 24/603 -> 6/138 by
# removing its duplicate Allow formatter; db-15 raised
# the facade src/core/teamchat.c 875/36662 -> 885/37184
# for its future-reply orphan audit, same concern, then
# 885/37184 -> 888/37337 for the parent-exists JOIN that
# keeps future disjoint from dangling; api-16 grew
# src/api/allow_header.c 67/1978 -> 79/2379 for the
# server-wide Allow line + shared const-line writer and
# src/api/options_method.c 6/138 -> 12/314 for the
# asterisk-form judgement, same concerns; db-16 raised
# the facade 888/37337 -> 891/37482 for the same-room
# IS that keeps future disjoint from cross-room).
# security-16 (rebased over api-16/db-16) added
# src/security/body_framing.c (33/1182), its own
# one-concern module for bytes-past-Content-Length
# refusal.
# api-17 added src/api/absolute_form_api17.c
# (57/1739), its own one-concern module for the
# absolute-form target judgement.
# security-17 added
# src/security/reserved_confusable_security17.c
# (234/8617), its own one-concern module for lookalike
# reserved/role-name refusal.
# db-18 added src/db/trigger_guard.c (113/4203), its own
# one-concern module for unexpected-trigger refusal in doctor.
# security-18 added
# src/security/fetch_site_security18.c (82/2724), its
# own one-concern module for Fetch-Metadata
# cross-site POST refusal.
# api-18 added src/api/content_encoding_api18.c
# (88/2720), its own one-concern module for the
# declared content-coding judgement.
# security-19 added
# src/security/fetch_mode_security19.c (84/2755),
# its own one-concern module for Fetch-Metadata
# mode POST refusal.
# db-19 added src/db/extra_index_guard.c (264/9650), its
# own one-concern module for unexpected-index refusal.
# api-19 added src/api/accept_api19.c
# (208/6374) for the declared-Accept judgement
# and grew status_reason.c to 17/520 for 406.
# db-20 added src/db/view_guard.c (40/1343), its own
# one-concern module for unexpected-view refusal.
# security-20 added src/security/fetch_dest_security20.c
# (81/2643), its own one-concern module for Fetch-Metadata
# destination POST refusal.
# api-20 added src/api/if_match_api20.c
# (136/3975) for the declared-If-Match judgement
# and grew status_reason.c to 18/564 for 412.
# db-21 added src/db/extra_table_guard.c (51/1844),
# its own one-concern module for unexpected-table
# refusal.
# api-21 added src/api/if_none_match_api21.c
# (136/4037) for the declared-If-None-Match
# judgement and grew status_reason.c to 19/601
# for 304.
# security-21 added
# src/security/fetch_user_security21.c (81/2615),
# its own one-concern module for Fetch-Metadata
# user-activation POST refusal.
# db-22 added src/db/check_guard.c (167/5923), its
# own one-concern module for unexpected-CHECK
# refusal (stored-declaration token scan).
# api-22 added src/api/accept_encoding_api22.c
# (174/5250) for the declared-Accept-Encoding
# identity-exclusion judgement.
# api-23 added src/api/accept_language_api23.c
# (198/6044) for the declared-Accept-Language
# English-exclusion judgement.
# security-23 added
# src/security/upgrade_insecure_requests_security23.c
# (85/2616), its own one-concern module for
# Upgrade-Insecure-Requests POST refusal.
# db-23 added src/db/generated_guard.c (142/4995),
# its own one-concern module for unexpected-
# generated-column refusal (table_xinfo hidden flag).
# api-24 added src/api/accept_charset_api24.c
# (187/5652) for the declared-Accept-Charset
# UTF-8-exclusion judgement.
# security-24 added
# src/security/sec_purpose_security24.c (84/2592),
# its own one-concern module for Sec-Purpose POST
# refusal; arch-26 pins it (rebased over design-30).
# db-24 added src/db/conflict_guard.c (192/6581),
# its own one-concern module for unexpected
# ON CONFLICT clause refusal (stored-text scan).
# security-25 added
# src/security/purpose_security25.c (84/2557),
# its own one-concern module for legacy Purpose
# POST refusal.
# db-25 added src/db/autoincrement_guard.c
# (178/6091), its own one-concern module for
# unexpected AUTOINCREMENT refusal (stored-text
# scan).
# api-25 added src/api/cache_control_api25.c
# (126/3701) for the declared-Cache-Control
# only-if-cached judgement and grew
# status_reason.c to 20/641 for 504.
# security-26 added
# src/security/x_moz_security26.c (84/2547),
# its own one-concern module for legacy X-Moz
# POST refusal.
# api-26 added
# src/api/if_unmodified_since_api26.c
# (237/7348) for the declared
# If-Unmodified-Since judgement (three
# HTTP-date formats).
# db-26 added src/db/strict_guard.c
# (178/5864), its own one-concern module for
# unexpected STRICT refusal (stored-text
# scan).
# security-27 added
# src/security/x_purpose_security27.c
# (85/2597), its own one-concern module for
# legacy X-Purpose POST refusal.
# api-27 added
# src/api/content_digest_api27.c
# (73/2071) for the declared
# Content-Digest judgement.
# db-27 added src/db/deferrable_guard.c
# (178/5992), its own one-concern module
# for unexpected DEFERRABLE refusal (stored-text
# scan).
# api-28 added
# src/api/prefer_api28.c
# (73/2029) for the declared
# Prefer judgement.
# security-28 added
# src/security/method_override_security28.c
# (87/2598), its own
# one-concern module for
# X-HTTP-Method-Override POST refusal.
# db-28 added src/db/collate_guard_db28.c
# (178/5906), its own one-concern module
# for unexpected COLLATE refusal (stored-text
# scan).
# scan; re-pinned by arch-30 on rebase).
# db-29 added src/db/without_rowid_guard_db29.c
# (192/6549), its own one-concern module
# for unexpected WITHOUT ROWID refusal
# (stored-text scan).
# security-29 added
# src/security/connection_security29.c
# (125/3699), its own one-concern module for
# Connection hop-by-hop token POST refusal.
# security-30 added
# src/security/proxy_connection_security30.c
# (86/2544), its own one-concern module for
# Proxy-Connection POST refusal.
# api-29 added
# src/api/if_modified_since_api29.c
# (243/7574) for the declared
# If-Modified-Since judgement.
# api-30 added src/api/range_api30.c
# (160/5098) for the declared Range
# judgement.
# db-30 added src/db/partial_index_guard_db30.c
# (123/4247), its own one-concern module
# for unexpected partial-index refusal
# (index_list partial flag).
# api-31 added src/api/trailer_api31.c
# (112/3082) for the declared Trailer
# judgement; security-31 added
# src/security/keep_alive_security31.c
# (83/2467) for standalone Keep-Alive
# refusal, budget pinned here by api-31
# to close the arch15 red on main.
# api-32 added src/api/upgrade_api32.c
# (136/3701) for the declared Upgrade
# judgement.
# db-32 added src/db/desc_index_guard_db32.c
# (155/5317), its own one-concern module
# for unexpected DESC-index refusal
# (index_xinfo desc flag).
# security-32 added
# src/security/proxy_authorization_security32.c
# (82/2440) for Proxy-Authorization
# refusal.
# db-33 fix added src/db/auto_vacuum_guard_db33.c
# (32/1022), its own one-concern module
# for unexpected auto-vacuum refusal
# (PRAGMA auto_vacuum mode).
# api-33 added
# src/api/want_content_digest_api33.c
# (146/4249) for the declared
# Want-Content-Digest judgement.
# security-33 added
# src/security/set_cookie_security33.c
# (81/2381) for Set-Cookie refusal.
# db-34 added src/db/encoding_guard_db34.c
# (39/1239), its own one-concern module
# for unexpected-encoding refusal
# (PRAGMA encoding value).
# db-34 re-pin added src/api/sec_websocket_key_api34.c
# (107/3227): api-34 module landed
# without a size budget and blocked CI
# for every later push.
# security-34 added
# src/security/www_authenticate_security34.c
# (83/2431) for WWW-Authenticate
# refusal.
# db-35 added
# src/db/application_id_guard_db35.c
# (35/1092), its own one-concern module
# for foreign-application-id refusal
# (PRAGMA application_id value).
# api-35 added src/api/sec_websocket_version_api35.c
# (90/2688) for the declared
# Sec-WebSocket-Version judgement.
# db-36 added
# src/db/page_size_guard_db36.c
# (35/1020), its own one-concern module
# for unexpected-page-size refusal
# (PRAGMA page_size value).
# api-36 added src/api/sec_websocket_protocol_api36.c
# (113/3159) for the declared
# Sec-WebSocket-Protocol judgement.
# security-35 added
# src/security/proxy_authenticate_security35.c
# (83/2446) for Proxy-Authenticate
# refusal (rebased over peers).
# security-36 added
# src/security/via_security36.c
# (83/2296) for Via refusal
# (rebased over peers).
# api-37 added src/api/sec_websocket_extensions_api37.c
# (167/4833) for the declared
# Sec-WebSocket-Extensions judgement.
# db-37 added
# src/db/default_cache_size_guard_db37.c
# (36/1158), its own one-concern module
# for unexpected-default-cache-size
# refusal (PRAGMA default_cache_size,
# rebased over peers).
# security-37 added
# src/security/proxy_security37.c
# (83/2299) for Proxy refusal.
# api-38 added src/api/sec_websocket_accept_api38.c
# (107/3236) for the declared
# Sec-WebSocket-Accept judgement.
# db-38 added
# src/db/schema_format_guard_db38.c
# (35/1180), its own one-concern module
# for unexpected-schema-format
# refusal (header offset 44,
# rebased over peers).
# api-39 added src/api/early_data_api39.c
# (83/2459) for the declared
# Early-Data judgement.
# db-39 added
# src/db/reserved_header_guard_db39.c
# (37/1214), its own one-concern module
# for unexpected-reserved-header
# refusal (header offsets 72..91).
# security-38 added
# src/security/x_original_url_security38.c
# (85/2369) for X-Original-URL
# refusal.
# security-39 added
# src/security/x_rewrite_url_security39.c
# (85/2363) for X-Rewrite-URL
# refusal.
# db-40 added
# src/db/reserved_space_guard_db40.c
# (35/1113), its own one-concern module
# for unexpected-reserved-space
# refusal (header offset 20).
# api-40 added src/api/signature_input_api40.c
# (81/2367) for the declared
# Signature-Input judgement.
# api-41 added src/api/te_api41.c
# (120/3455) for the declared
# TE judgement.
# db-41 added
# src/db/incremental_vacuum_guard_db41.c
# (37/1268), its own one-concern module
# for unexpected-incremental-vacuum
# refusal (header offsets 64..67).
# security-40 added
# src/security/x_remote_user_security40.c
# (85/2370) for X-Remote-User
# refusal.
# security-41 added
# src/security/x_forwarded_user_security41.c
# (85/2388) for X-Forwarded-User
# refusal.
# db-42 added
# src/db/stat_table_guard_db42.c
# (36/1085), its own one-concern module
# for unexpected-ANALYZE-statistics
# refusal (sqlite_stat1/stat4).
# api-42 added src/api/signature_api42.c
# (81/2315) for the declared
# Signature judgement.
# security-42 added
# src/security/remote_user_security42.c
# (85/2358) for Remote-User
# refusal.
# api-43 added src/api/repr_digest_api43.c
# (78/2205) for the declared
# Repr-Digest judgement.
# db-43 added
# src/db/index_collate_guard_db43.c
# (171/5649), its own one-concern
# module for unexpected-index-COLLATE
# refusal (index_xinfo coll column).
# security-43 added
# src/security/remote_groups_security43.c
# (86/2386) for Remote-Groups
# refusal.
# api-44 added
# src/api/want_repr_digest_api44.c
# (146/4234) for the declared
# Want-Repr-Digest judgement.
# db-44 added
# src/db/pk_desc_guard_db44.c
# (148/4661), its own one-concern
# module for unexpected-pk-DESC
# refusal (pk autoindex desc flag).
# security-44 added
# src/security/x_forwarded_email_security44.c
# (176/4865) for X-Forwarded-Email
# refusal.
# api-45 added
# src/api/http2_settings_api45.c
# (107/3200) for the declared
# HTTP2-Settings judgement.
# db-45 added
# src/db/extra_notnull_guard_db45.c
# (285/8607), its own one-concern
# module for unexpected-NOT-NULL
# refusal (table_info notnull flag).
# db-46 added
# src/db/extra_default_guard_db46.c
# (208/6415), its own one-concern
# module for unexpected-DEFAULT
# refusal (table_info dflt_value).
# api-46 added
# src/api/content_md5_api46.c
# (102/2945) for the declared
# Content-MD5 judgement.
# security-45 added src/security/x_forwarded_groups_security45.c
# (138/3788) for X-Forwarded-Groups
# refusal.
# security-46 added src/security/x_auth_request_user_security46.c
# (127/3448) for X-Auth-Request-User
# refusal.
# db-47 added
# src/db/nonpositive_id_guard_db47.c
# (162/5035), its own one-concern
# module for non-positive-id
# refusal (COUNT id IS NULL OR id<=0).
# db-48 added
# src/db/text_storage_guard_db48.c
# (179/5614), its own one-concern
# module for text-storage refusal
# (typeof on canonical TEXT columns).
# db-49 added
# src/db/empty_payload_guard_db49.c
# (165/5069), its own one-concern
# module for empty-payload refusal
# (payload column ='').
# db-50 added
# src/db/utf8_text_guard_db50.c
# (236/6989), its own one-concern
# module for utf8-text refusal
# (RFC 3629 on TEXT values).
# db-51 added
# src/db/nul_text_guard_db51.c
# (196/5769), its own one-concern
# module for nul-text refusal
# (byte-length NUL scan).
# db-52 added
# src/db/control_text_guard_db52.c
# (217/6461), its own one-concern
# module for control-text refusal
# (byte scan, tab/LF/CR exempt).
# db-53 added
# src/db/created_stamp_guard_db53.c
# (246/7289), its own one-concern
# module for created-stamp refusal
# (calendar-real stored shape).
# db-54 added
# src/db/task_status_guard_db54.c
# (161/4662), its own one-concern
# module for task-status refusal
# (closed status vocabulary).
# db-55 added
# src/db/future_created_guard_db55.c
# (260/7858), its own one-concern
# module for future-created
# refusal (stamp after clock).
# db-56 added
# src/db/created_order_guard_db56.c
# (234/6893), its own one-concern
# module for created-order
# refusal (stamp steps back).
# db-57 added
# src/db/created_parent_guard_db57.c
# (257/7930), its own one-concern
# module for created-parent
# refusal (child predates parent).
# db-58 added
# src/db/null_created_guard_db58.c
# (171/5161), its own one-concern
# module for null-created
# refusal (stored NULL stamp).
# db-59 added
# src/db/null_default_guard_db59.c
# (159/4729), its own one-concern
# module for null-default
# refusal (stored NULL status/
# reply_to).
# db-59 fix shrank
# src/db/null_default_guard_db59.c
# to (122/3477) rescoping to
# tasks.status only.
# db-60 added
# src/db/null_reference_guard_db60.c
# (189/5929), its own one-concern
# module for null-reference
# refusal (stored NULL room/agent
# reference).
# db-61 added
# src/db/c1_text_guard_db61.c
# (220/6393), its own one-concern
# module for c1-text refusal
# (stored C1 control in TEXT).
# db-62 added
# src/db/bidi_text_guard_db62.c
# (234/6825), its own one-concern
# module for bidi-text refusal
# (stored bidi control in TEXT).
# db-63 added
# src/db/tag_text_guard_db63.c
# (225/6559), its own one-concern
# module for tag-text refusal
# (stored Tags char in TEXT).
# db-64 added
# src/db/noncharacter_text_guard_db64.c
# (253/7886), its own one-concern
# module for noncharacter-text
# refusal (stored noncharacter
# in TEXT).
# db-65 added
# src/db/private_use_text_guard_db65.c
# (265/8279), its own one-concern
# module for private-use-text
# refusal (stored private-use
# code point in TEXT).
# db-66 added
# src/db/zero_width_text_guard_db66.c
# (229/6888), its own one-concern
# module for zero-width-text
# refusal (stored zero-width
# format character in TEXT).
# db-67 added
# src/db/separator_text_guard_db67.c
# (225/6682), its own one-concern
# module for separator-text
# refusal (stored line/paragraph
# separator in TEXT).
# db-69 added
# src/db/replacement_text_guard_db69.c
# (220/6651), its own one-concern
# module for replacement-text
# refusal (stored U+FFFD in TEXT).
# db-71 added
# src/db/invisible_operator_text_guard_db71.c
# (231/7126), its own one-concern
# module for invisible-operator-text
# refusal (stored U+2061-U+2064 in TEXT).
# db-72 added
# src/db/deprecated_format_text_guard_db72.c
# (235/7168), its own one-concern
# module for deprecated-format-text
# refusal (stored U+206A-U+206F in TEXT).
# db-73 added
# src/db/object_replacement_text_guard_db73.c
# (229/7065), its own one-concern
# module for object-replacement-text
# refusal (stored U+FFFC in TEXT).
# db-74 added
# src/db/soft_hyphen_text_guard_db74.c
# (229/6780), its own one-concern
# module for soft-hyphen-text
# refusal (stored U+00AD in TEXT).
# db-75 added
# src/db/grapheme_joiner_text_guard_db75.c
# (228/6856), its own one-concern
# module for grapheme-joiner-text
# refusal (stored U+034F in TEXT).
# db-79 added
# src/db/specials_unassigned_text_guard_db79.c
# (237/7294), its own one-concern
# module for specials-unassigned-text
# refusal (stored U+FFF0-U+FFF8 in TEXT).
# db-80 added
# src/db/unassigned_format_text_guard_db80.c
# (234/7111), its own one-concern
# module for unassigned-format-text
# refusal (stored U+2065 in TEXT).
# db-81 added
# src/db/shorthand_format_text_guard_db81.c
# (234/7085), its own one-concern
# module for shorthand-format-text
# refusal (stored U+1BCA0-U+1BCA3 in TEXT).
# db-82 added
# src/db/musical_format_text_guard_db82.c
# (236/7049), its own one-concern
# module for musical-format-text
# refusal (stored U+1D173-U+1D17A in TEXT).
# db-84 added
# src/db/egyptian_format_text_guard_db84.c
# (237/7093), its own one-concern
# module for egyptian-format-text
# refusal (stored U+13430-U+1343F in TEXT).
# db-87 added
# src/db/mongolian_format_text_guard_db87.c
# (238/7156), its own one-concern
# module for mongolian-format-text
# refusal (stored U+180B-U+180F in TEXT).
# db-89 added
# src/db/arabic_format_text_guard_db89.c
# (235/6946), its own one-concern
# module for arabic-format-text
# refusal (stored U+0600-U+0605 in TEXT).
# db-90 added
# src/db/arabic_currency_mark_
# text_guard_db90.c
# (239/7311), its own one-concern
# module for arabic-currency-mark-
# text refusal (stored
# U+0890-U+0891 in TEXT).
# db-91 added
# src/db/arabic_end_of_ayah_
# text_guard_db91.c, its own
# one-concern module for
# arabic-end-of-ayah-text
# refusal (stored U+06DD
# in TEXT).
# db-95 added
# src/db/syriac_abbreviation_
# text_guard_db95.c
# (221/6783), its own one-concern
# module for syriac-
# abbreviation-text refusal
# (stored U+070F in TEXT).
# db-99 added
# src/db/brahmi_number_joiner_
# text_guard_db99.c
# (223/6896), its own one-concern
# module for brahmi-number-
# joiner-text refusal
# (stored U+110CD in TEXT).
# db-103 added
# src/db/braille_blank_
# text_guard_db103.c
# (222/6596), its own one-concern
# module for braille-blank-
# text refusal
# (stored U+2800 in TEXT).
# db-105 added
# src/db/arabic_end_
# text_guard_db105.c
# (223/6497), its own one-concern
# module for arabic-end-
# text refusal
# (stored U+061D in TEXT).
# Raising any entry needs a named reason in the same commit.
# api-47 added
# src/api/want_digest_api47.c
# (162/4557) for the declared
# Want-Digest judgement.
# api-48 added
# src/api/a_im_api48.c
# (162/4518) for the declared
# A-IM judgement.
# security-47 added src/security/x_auth_request_email_security47.c
# (176/4876) for X-Auth-Request-Email
# refusal.
# security-48 added src/security/x_auth_request_groups_security48.c
# (138/3803) for X-Auth-Request-Groups
# refusal.
# security-49 added
# src/security/x_auth_request_preferred_username_security49.c
# (127/3555) for the
# X-Auth-Request-Preferred-Username
# refusal.
# api-49 added
# src/api/delta_base_api49.c
# (105/2993) for the declared
# Delta-Base judgement.
# api-50 added
# src/api/lock_token_api50.c
# (130/3649) for the declared
# Lock-Token judgement.
# security-50 added
# src/security/x_auth_request_access_token_security50.c
# (127/3587) for the
# X-Auth-Request-Access-Token
# refusal.
# api-51 added
# src/api/depth_api51.c
# (82/2310) for the declared
# Depth judgement.
# api-52 added
# src/api/timeout_api52.c
# (100/2820) for the declared
# Timeout judgement.
# security-51 added
# src/security/x_auth_request_id_token_security51.c
# (131/3628) for the
# X-Auth-Request-Id-Token
# refusal.
# security-52 added
# src/security/x_forwarded_preferred_username_security52.c
# (127/3540) for the
# X-Forwarded-Preferred-Username
# refusal.
# api-53 added
# src/api/if_api53.c
# (133/3589) for the declared
# If judgement.
# api-54 added
# src/api/overwrite_api54.c
# (83/2339) for the declared
# Overwrite judgement.
# security-53 added
# src/security/remote_email_security53.c
# (176/4840) for the Remote-Email
# refusal.
# security-54 added
# src/security/remote_name_security54.c
# (139/3754) for the Remote-Name
# refusal.
# api-55 added
# src/api/destination_api55.c
# (129/3585) for the declared
# Destination judgement.
# api-56 added
# src/api/apply_to_redirect_ref_api56.c
# (87/2502) for the declared
# Apply-To-Redirect-Ref judgement.
# security-55 added
# src/security/x_forwarded_name_security55.c
# (139/3779) for the
# X-Forwarded-Name refusal.
# security-56 added
# src/security/x_forwarded_roles_security56.c
# (138/3774) for the
# X-Forwarded-Roles refusal.
# api-57 added
# src/api/position_api57.c
# (138/3759) for the declared
# Position judgement.
# security-57 added
# src/security/x_forwarded_access_token_security57.c
# (127/3572) for the
# X-Forwarded-Access-Token refusal.
# api-58 added
# src/api/ordering_type_api58.c
# (136/3615) for the declared
# Ordering-Type judgement.
# security-58 added
# src/security/x_forwarded_id_token_security58.c
# (131/3613) for the
# X-Forwarded-Id-Token refusal.
# api-59 added
# src/api/schedule_reply_api59.c
# (87/2454) for the declared
# Schedule-Reply judgement.
# api-60 added
# src/api/if_schedule_tag_match_api60.c
# (104/2930) for the declared
# If-Schedule-Tag-Match judgement.
# security-59 added
# src/security/x_forwarded_subject_security59.c
# (129/3522) for the
# X-Forwarded-Subject refusal.
# api-61 added
# src/api/schedule_tag_api61.c
# (104/2885) for the declared
# Schedule-Tag judgement.
# security-60 added
# src/security/x_authentik_username_security60.c
# (128/3496) for the
# X-Authentik-Username refusal.
# security-61 added
# src/security/x_authentik_email_security61.c
# (176/4865) for the
# X-Authentik-Email refusal.
# api-62 added
# src/api/caldav_timezones_api62.c
# (85/2376) for the declared
# CalDAV-Timezones judgement.
# security-62 added
# src/security/x_authentik_groups_security62.c
# (140/3826) for the
# X-Authentik-Groups refusal.
# api-63 added
# src/api/brief_api63.c
# (83/2301) for the declared
# Brief judgement.
# security-63 added
# src/security/x_authentik_uid_security63.c
# (116/3136) for the
# X-Authentik-Uid refusal.
# api-64 added
# src/api/originator_api64.c
# (126/3433) for the declared
# Originator judgement.
# security-64 added
# src/security/x_authentik_jwt_security64.c
# (131/3561) for the
# X-Authentik-Jwt refusal.
# security-65 added
# src/security/x_authentik_name_security65.c
# (140/3784) for the
# X-Authentik-Name refusal.
BUDGETS = {
    "src/api/absolute_form_api17.c": (57, 1739),
    "src/api/sec_websocket_key_api34.c": (107, 3227),
    "src/api/sec_websocket_version_api35.c": (90, 2688),
    "src/api/sec_websocket_protocol_api36.c": (113, 3159),
    "src/api/sec_websocket_extensions_api37.c": (167, 4833),
    "src/api/sec_websocket_accept_api38.c": (107, 3236),
    "src/api/early_data_api39.c": (83, 2459),
    "src/api/signature_input_api40.c": (81, 2367),
    "src/api/te_api41.c": (120, 3455),
    "src/api/signature_api42.c": (81, 2315),
    "src/api/repr_digest_api43.c": (78, 2205),
    "src/api/want_repr_digest_api44.c": (146, 4234),
    "src/api/http2_settings_api45.c": (107, 3200),
    "src/api/content_md5_api46.c": (102, 2945),
    "src/api/want_digest_api47.c": (162, 4557),
    "src/api/a_im_api48.c": (162, 4518),
    "src/api/delta_base_api49.c": (105, 2993),
    "src/api/lock_token_api50.c": (130, 3649),
    "src/api/depth_api51.c": (82, 2310),
    "src/api/timeout_api52.c": (100, 2820),
    "src/api/if_api53.c": (133, 3589),
    "src/api/overwrite_api54.c": (83, 2339),
    "src/api/destination_api55.c": (129, 3585),
    "src/api/apply_to_redirect_ref_api56.c": (87, 2502),
    "src/api/position_api57.c": (138, 3759),
    "src/api/ordering_type_api58.c": (136, 3615),
    "src/api/schedule_reply_api59.c": (87, 2454),
    "src/api/if_schedule_tag_match_api60.c": (104, 2930),
    "src/api/schedule_tag_api61.c": (104, 2885),
    "src/api/caldav_timezones_api62.c": (85, 2376),
    "src/api/brief_api63.c": (83, 2301),
    "src/api/originator_api64.c": (126, 3433),
    "src/api/accept_api19.c": (208, 6374),
    "src/api/accept_encoding_api22.c": (174, 5250),
    "src/api/accept_charset_api24.c": (187, 5652),
    "src/api/accept_language_api23.c": (198, 6044),
    "src/api/allow_header.c": (79, 2379),
    "src/api/cache_control_api25.c": (126, 3701),
    "src/api/content_digest_api27.c": (73, 2071),
    "src/api/content_encoding_api18.c": (88, 2720),
    "src/api/content_type.c": (76, 2376),
    "src/api/date_header.c": (64, 2570),
    "src/api/form.c": (116, 3849),
    "src/api/format.c": (45, 1654),
    "src/api/head_method.c": (11, 300),
    "src/api/if_match_api20.c": (136, 3975),
    "src/api/if_modified_since_api29.c": (243, 7574),
    "src/api/if_none_match_api21.c": (136, 4037),
    "src/api/if_unmodified_since_api26.c": (237, 7348),
    "src/api/id_parse.c": (16, 477),
    "src/api/message_time.c": (92, 2542),
    "src/api/options_method.c": (12, 314),
    "src/api/pagination.c": (50, 1582),
    "src/api/post_content_type.c": (129, 3984),
    "src/api/prefer_api28.c": (73, 2029),
    "src/api/range_api30.c": (160, 5098),
    "src/api/trailer_api31.c": (112, 3082),
    "src/api/upgrade_api32.c": (136, 3701),
    "src/api/want_content_digest_api33.c": (146, 4249),
    "src/api/room_name.c": (18, 446),
    "src/api/room_param.c": (33, 1153),
    "src/api/status_reason.c": (20, 641),
    "src/api/wait_params.c": (26, 834),
    "src/core/core.c": (86, 4048),
    "src/core/teamchat.c": (891, 37482),
    "src/db/application_id_guard_db35.c": (35, 1092),
    "src/db/autoincrement_guard.c": (178, 6091),
    "src/db/backup.c": (111, 3681),
    "src/db/check_guard.c": (167, 5923),
    "src/db/collate_guard_db28.c": (178, 5906),
    "src/db/without_rowid_guard_db29.c": (192, 6549),
    "src/db/conflict_guard.c": (192, 6581),
    "src/db/db.c": (380, 16545),
    "src/db/extra_index_guard.c": (264, 9650),
    "src/db/extra_table_guard.c": (51, 1844),
    "src/db/deferrable_guard.c": (178, 5992),
    "src/db/default_guard.c": (127, 4993),
    "src/db/fk_guard.c": (136, 5083),
    "src/db/generated_guard.c": (142, 4995),
    "src/db/health.c": (92, 3395),
    "src/db/index_guard.c": (131, 5090),
    "src/db/notnull_guard.c": (119, 4417),
    "src/db/desc_index_guard_db32.c": (155, 5317),
    "src/db/auto_vacuum_guard_db33.c": (32, 1022),
    "src/db/encoding_guard_db34.c": (39, 1239),
    "src/db/partial_index_guard_db30.c": (123, 4247),
    "src/db/page_size_guard_db36.c": (35, 1020),
    "src/db/default_cache_size_guard_db37.c": (36, 1158),
    "src/db/schema_format_guard_db38.c": (35, 1180),
    "src/db/reserved_header_guard_db39.c": (37, 1214),
    "src/db/reserved_space_guard_db40.c": (35, 1113),
    "src/db/incremental_vacuum_guard_db41.c": (37, 1268),
    "src/db/stat_table_guard_db42.c": (36, 1085),
    "src/db/index_collate_guard_db43.c": (171, 5649),
    "src/db/pk_desc_guard_db44.c": (148, 4661),
    "src/db/extra_notnull_guard_db45.c": (285, 8607),
    "src/db/extra_default_guard_db46.c": (208, 6415),
    "src/db/nonpositive_id_guard_db47.c": (162, 5035),
    "src/db/text_storage_guard_db48.c": (179, 5614),
    "src/db/empty_payload_guard_db49.c": (165, 5069),
    "src/db/utf8_text_guard_db50.c": (236, 6989),
    "src/db/nul_text_guard_db51.c": (196, 5769),
    "src/db/control_text_guard_db52.c": (217, 6461),
    "src/db/created_stamp_guard_db53.c": (246, 7289),
    "src/db/task_status_guard_db54.c": (161, 4662),
    "src/db/future_created_guard_db55.c": (260, 7858),
    "src/db/created_order_guard_db56.c": (234, 6893),
    "src/db/created_parent_guard_db57.c": (257, 7930),
    "src/db/null_created_guard_db58.c": (171, 5161),
    "src/db/null_default_guard_db59.c": (122, 3477),
    "src/db/null_reference_guard_db60.c": (189, 5929),
    "src/db/c1_text_guard_db61.c": (220, 6393),
    "src/db/bidi_text_guard_db62.c": (234, 6825),
    "src/db/tag_text_guard_db63.c": (225, 6559),
    "src/db/noncharacter_text_guard_db64.c": (253, 7886),
    "src/db/private_use_text_guard_db65.c": (265, 8279),
    "src/db/zero_width_text_guard_db66.c": (229, 6888),
    "src/db/separator_text_guard_db67.c": (225, 6682),
    "src/db/replacement_text_guard_db69.c": (220, 6651),
    "src/db/invisible_operator_text_guard_db71.c": (231, 7126),
    "src/db/deprecated_format_text_guard_db72.c": (235, 7168),
    "src/db/object_replacement_text_guard_db73.c": (229, 7065),
    "src/db/soft_hyphen_text_guard_db74.c": (229, 6780),
    "src/db/grapheme_joiner_text_guard_db75.c": (228, 6856),
    "src/db/specials_unassigned_text_guard_db79.c": (237, 7294),
    "src/db/unassigned_format_text_guard_db80.c": (234, 7111),
    "src/db/shorthand_format_text_guard_db81.c": (234, 7085),
    "src/db/musical_format_text_guard_db82.c": (236, 7049),
    "src/db/egyptian_format_text_guard_db84.c": (237, 7093),
    "src/db/mongolian_format_text_guard_db87.c": (238, 7156),
    "src/db/arabic_format_text_guard_db89.c": (235, 6946),
    "src/db/arabic_currency_mark_text_guard_db90.c": (239, 7311),
    "src/db/arabic_end_of_ayah_text_guard_db91.c": (221, 6754),
    "src/db/syriac_abbreviation_text_guard_db95.c": (221, 6783),
    "src/db/brahmi_number_joiner_text_guard_db99.c": (223, 6896),
    "src/db/braille_blank_text_guard_db103.c": (222, 6596),
    "src/db/arabic_end_text_guard_db105.c": (223, 6497),
    "src/db/pragma_guard.c": (72, 2717),
    "src/db/strict_guard.c": (178, 5864),
    "src/db/table_guard.c": (173, 6594),
    "src/db/trigger_guard.c": (113, 4203),
    "src/db/txn.c": (101, 3054),
    "src/db/unique_guard.c": (198, 7488),
    "src/db/view_guard.c": (40, 1343),
    "src/loss/loss.c": (19, 687),
    "src/security/body_framing.c": (33, 1182),
    "src/security/consttime.c": (31, 1083),
    "src/security/content_length.c": (54, 1665),
    "src/security/escape.c": (38, 1241),
    "src/security/expect_header.c": (97, 3128),
    "src/security/fetch_dest_security20.c": (81, 2643),
    "src/security/fetch_mode_security19.c": (84, 2755),
    "src/security/fetch_site_security18.c": (82, 2724),
    "src/security/fetch_user_security21.c": (81, 2615),
    "src/security/header_bytes.c": (40, 1266),
    "src/security/header_field_line.c": (47, 1663),
    "src/security/header_fold.c": (40, 1426),
    "src/security/header_name_pad.c": (45, 1663),
    "src/security/header_name_token.c": (66, 2251),
    "src/security/host_header.c": (95, 3337),
    "src/security/origin_guard.c": (170, 5634),
    "src/security/purpose_security25.c": (84, 2557),
    "src/security/x_moz_security26.c": (84, 2547),
    "src/security/x_purpose_security27.c": (85, 2597),
    "src/security/method_override_security28.c": (87, 2598),
    "src/security/connection_security29.c": (125, 3699),
    "src/security/proxy_connection_security30.c": (86, 2544),
    "src/security/keep_alive_security31.c": (83, 2467),
    "src/security/proxy_authorization_security32.c": (82, 2440),
    "src/security/owner_token.c": (47, 1769),
    "src/security/reply_integrity.c": (40, 1275),
    "src/security/request_line.c": (38, 1541),
    "src/security/reserved_confusable_security17.c": (234, 8617),
    "src/security/route_guard.c": (34, 1159),
    "src/security/sec_purpose_security24.c": (84, 2592),
    "src/security/security.c": (117, 4864),
    "src/security/set_cookie_security33.c": (81, 2381),
    "src/security/www_authenticate_security34.c": (83, 2431),
    "src/security/proxy_authenticate_security35.c": (83, 2446),
    "src/security/via_security36.c": (83, 2296),
    "src/security/proxy_security37.c": (83, 2299),
    "src/security/x_original_url_security38.c": (85, 2369),
    "src/security/x_rewrite_url_security39.c": (85, 2363),
    "src/security/x_remote_user_security40.c": (85, 2370),
    "src/security/x_forwarded_user_security41.c": (85, 2388),
    "src/security/remote_user_security42.c": (85, 2358),
    "src/security/remote_groups_security43.c": (86, 2386),
    "src/security/x_forwarded_email_security44.c": (176, 4865),
    "src/security/x_forwarded_groups_security45.c": (138, 3788),
    "src/security/x_auth_request_user_security46.c": (127, 3448),
    "src/security/x_auth_request_email_security47.c": (176, 4876),
    "src/security/x_auth_request_groups_security48.c": (138, 3803),
    "src/security/x_auth_request_preferred_username_security49.c": (127, 3555),
    "src/security/x_auth_request_access_token_security50.c": (127, 3587),
    "src/security/x_auth_request_id_token_security51.c": (131, 3628),
    "src/security/x_forwarded_preferred_username_security52.c": (127, 3540),
    "src/security/remote_email_security53.c": (176, 4840),
    "src/security/remote_name_security54.c": (139, 3754),
    "src/security/x_forwarded_name_security55.c": (139, 3779),
    "src/security/x_forwarded_roles_security56.c": (138, 3774),
    "src/security/x_forwarded_access_token_security57.c": (127, 3572),
    "src/security/x_forwarded_id_token_security58.c": (131, 3613),
    "src/security/x_forwarded_subject_security59.c": (129, 3522),
    "src/security/x_authentik_username_security60.c": (128, 3496),
    "src/security/x_authentik_email_security61.c": (176, 4865),
    "src/security/x_authentik_groups_security62.c": (140, 3826),
    "src/security/x_authentik_uid_security63.c": (116, 3136),
    "src/security/x_authentik_jwt_security64.c": (131, 3561),
    "src/security/x_authentik_name_security65.c": (140, 3784),
    "src/security/transfer_encoding.c": (45, 1586),
    "src/security/upgrade_insecure_requests_security23.c": (85, 2616),
}

# How far a module may shrink below budget before the budget
# must be tightened in the same push (the ratchet tooth).
# Smaller than arch-14's entry slack: modules are smaller.
LINE_SLACK = 10
BYTE_SLACK = 512

# Floor below today's 44 modules, so a collapsed glob cannot
# pass vacuously even if the budget table were gutted with it.
MIN_MODULES = 40


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(modules, budgets, min_modules=0):
    """modules: {path: bytes}; budgets as BUDGETS.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(modules) < min_modules:
        problems.append(
            "only %d src modules found (floor %d); glob or "
            "tree collapsed" % (len(modules), min_modules)
        )
    for path in sorted(set(modules) - set(budgets)):
        problems.append(
            "%s: new module with no size budget -- add a "
            "BUDGETS entry in "
            "tests/arch15_module_size_ratchet_guard.py in this "
            "push, sized to its one concern" % path
        )
    for path in sorted(set(budgets) - set(modules)):
        problems.append(
            "%s: budgeted module missing -- remove its BUDGETS "
            "entry in this push if the module is gone" % path
        )
    for path in sorted(set(modules) & set(budgets)):
        line_budget, byte_budget = budgets[path]
        data = modules[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty module" % path)
            continue
        if lines > line_budget:
            problems.append(
                "%s: %d lines over budget %d -- split the new "
                "concern into its own module, or raise the "
                "budget in "
                "tests/arch15_module_size_ratchet_guard.py with "
                "a named reason in this commit"
                % (path, lines, line_budget)
            )
        if nbytes > byte_budget:
            problems.append(
                "%s: %d bytes over budget %d -- split the new "
                "concern into its own module, or raise the "
                "budget in "
                "tests/arch15_module_size_ratchet_guard.py with "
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
    budgets = {"src/a.c": (10, 100), "src/b.c": (10, 100)}
    good_a = b"x\n" * 10
    good = {"src/a.c": good_a, "src/b.c": good_a}
    cases = [
        ("positive", good, budgets, 0, False),
        ("over line budget",
         {"src/a.c": good_a + b"y\n", "src/b.c": good_a},
         budgets, 0, True),
        ("over byte budget (long-line stuffing)",
         {"src/a.c": b"z" * 200 + b"\n" + b"x\n" * 9,
          "src/b.c": good_a},
         budgets, 0, True),
        ("new module without budget",
         {"src/a.c": good_a, "src/b.c": good_a,
          "src/c.c": good_a},
         budgets, 0, True),
        ("budgeted module missing",
         {"src/a.c": good_a},
         budgets, 0, True),
        ("empty module",
         {"src/a.c": b"", "src/b.c": good_a},
         budgets, 0, True),
        ("stale budget slack (ratchet tooth)",
         good,
         {"src/a.c": (100, 10000), "src/b.c": (10, 100)},
         0, True),
        ("module floor",
         good, budgets, 99, True),
    ]
    failures = []
    for name, modules, case_budgets, floor, expect in cases:
        problems = check(modules, case_budgets, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s" % (name, problems)
            )
    return failures


def main():
    failures = synthetic_controls()
    modules = {}
    for path in sorted(ROOT.glob("src/**/*.c")):
        modules[path.relative_to(ROOT).as_posix()] = \
            path.read_bytes()
    failures.extend(check(modules, BUDGETS, MIN_MODULES))
    if failures:
        for failure in failures:
            print("arch15-module-size-ratchet FAIL: %s" % failure)
        return 1
    largest = max(modules, key=lambda p: line_count(modules[p]))
    print("arch15-module-size-ratchet-ok (%d modules, largest "
          "%s %d/%d lines)"
          % (len(modules), largest, line_count(modules[largest]),
             BUDGETS[largest][0]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
