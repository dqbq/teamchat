/* teamserver: HTTP front-end for teamchat (C + SQLite).
   Serves one static page; API: GET /api/messages?room=&since=&limit=, GET /api/wait?room=&since=&timeout=, POST /api/post
   body room=..&agent=..&body=.. (urlencoded). @brainGAS mentions are
   stored as orders in tasks table for the coordinator. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <sys/time.h>
#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <time.h>
#include <sqlite3.h>
#include "src/db/db.h"
#include "src/core/core.h"
#include "src/security/security.h"
#include "src/security/route_guard.h"
#include "src/security/owner_token.h"
#include "src/security/reply_integrity.h"
#include "src/security/content_length.h"
#include "src/security/transfer_encoding.h"
#include "src/security/header_bytes.h"
#include "src/security/header_fold.h"
#include "src/security/header_name_pad.h"
#include "src/security/header_field_line.h"
#include "src/security/header_name_token.h"
#include "src/security/request_line.h"
#include "src/security/host_header.h"
#include "src/security/expect_header.h"
#include "src/security/origin_guard.h"
#include "src/security/body_framing.h"
#include "src/security/reserved_confusable_security17.h"
#include "src/security/fetch_site_security18.h"
#include "src/security/fetch_mode_security19.h"
#include "src/security/fetch_dest_security20.h"
#include "src/security/fetch_user_security21.h"
#include "src/security/upgrade_insecure_requests_security23.h"
#include "src/security/sec_purpose_security24.h"
#include "src/security/purpose_security25.h"
#include "src/security/x_moz_security26.h"
#include "src/security/x_purpose_security27.h"
#include "src/security/method_override_security28.h"
#include "src/security/connection_security29.h"
#include "src/security/proxy_connection_security30.h"
#include "src/security/keep_alive_security31.h"
#include "src/security/proxy_authorization_security32.h"
#include "src/security/set_cookie_security33.h"
#include "src/security/www_authenticate_security34.h"
#include "src/security/proxy_authenticate_security35.h"
#include "src/security/via_security36.h"
#include "src/security/proxy_security37.h"
#include "src/security/x_original_url_security38.h"
#include "src/security/x_rewrite_url_security39.h"
#include "src/security/x_remote_user_security40.h"
#include "src/security/x_forwarded_user_security41.h"
#include "src/security/remote_user_security42.h"
#include "src/security/remote_groups_security43.h"
#include "src/security/x_forwarded_email_security44.h"
#include "src/security/x_forwarded_groups_security45.h"
#include "src/security/x_auth_request_user_security46.h"
#include "src/security/x_auth_request_email_security47.h"
#include "src/security/x_auth_request_groups_security48.h"
#include "src/security/x_auth_request_preferred_username_security49.h"
#include "src/security/x_auth_request_access_token_security50.h"
#include "src/security/x_auth_request_id_token_security51.h"
#include "src/security/x_forwarded_preferred_username_security52.h"
#include "src/security/remote_email_security53.h"
#include "src/security/remote_name_security54.h"
#include "src/security/x_forwarded_name_security55.h"
#include "src/security/x_forwarded_roles_security56.h"
#include "src/security/x_forwarded_access_token_security57.h"
#include "src/security/x_forwarded_id_token_security58.h"
#include "src/security/x_forwarded_subject_security59.h"
#include "src/security/x_authentik_username_security60.h"
#include "src/security/x_authentik_email_security61.h"
#include "src/security/x_authentik_groups_security62.h"
#include "src/security/x_authentik_uid_security63.h"
#include "src/security/x_authentik_jwt_security64.h"
#include "src/security/x_authentik_name_security65.h"
#include "src/security/escape_js.h"
#include "src/api/format.h"
#include "src/api/pagination.h"
#include "src/api/form.h"
#include "src/api/wait_params.h"
#include "src/api/message_time.h"
#include "src/api/room_param.h"
#include "src/api/room_name.h"
#include "src/api/status_reason.h"
#include "src/api/allow_header.h"
#include "src/api/date_header.h"
#include "src/api/content_type.h"
#include "src/api/post_content_type.h"
#include "src/api/head_method.h"
#include "src/api/options_method.h"
#include "src/api/absolute_form_api17.h"
#include "src/api/content_encoding_api18.h"
#include "src/api/accept_api19.h"
#include "src/api/if_match_api20.h"
#include "src/api/if_none_match_api21.h"
#include "src/api/accept_encoding_api22.h"
#include "src/api/accept_language_api23.h"
#include "src/api/accept_charset_api24.h"
#include "src/api/cache_control_api25.h"
#include "src/api/if_unmodified_since_api26.h"
#include "src/api/content_digest_api27.h"
#include "src/api/prefer_api28.h"
#include "src/api/if_modified_since_api29.h"
#include "src/api/range_api30.h"
#include "src/api/trailer_api31.h"
#include "src/api/upgrade_api32.h"
#include "src/api/want_content_digest_api33.h"
#include "src/api/sec_websocket_key_api34.h"
#include "src/api/sec_websocket_version_api35.h"
#include "src/api/sec_websocket_protocol_api36.h"
#include "src/api/sec_websocket_extensions_api37.h"
#include "src/api/sec_websocket_accept_api38.h"
#include "src/api/early_data_api39.h"
#include "src/api/signature_input_api40.h"
#include "src/api/te_api41.h"
#include "src/api/signature_api42.h"
#include "src/api/repr_digest_api43.h"
#include "src/api/want_repr_digest_api44.h"
#include "src/api/http2_settings_api45.h"
#include "src/api/content_md5_api46.h"
#include "src/api/want_digest_api47.h"
#include "src/api/a_im_api48.h"
#include "src/api/delta_base_api49.h"
#include "src/api/lock_token_api50.h"
#include "src/api/depth_api51.h"
#include "src/api/timeout_api52.h"
#include "src/api/if_api53.h"
#include "src/api/overwrite_api54.h"
#include "src/api/destination_api55.h"
#include "src/api/apply_to_redirect_ref_api56.h"
#include "src/api/position_api57.h"
#include "src/api/ordering_type_api58.h"
#include "src/api/schedule_reply_api59.h"
#include "src/api/if_schedule_tag_match_api60.h"
#include "src/api/schedule_tag_api61.h"
#include "src/api/caldav_timezones_api62.h"
#include "src/api/brief_api63.h"
#include "src/api/originator_api64.h"
static sqlite3 *db;
/* api-13: set per request in main (one request per
   forked child); send_resp_status_extra consults it. */
static int head_only;
static const char *PAGE =
"<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1,viewport-fit=cover'>"
"<title>teamchat — agent team</title><style>"
"*{box-sizing:border-box}body{font-family:system-ui,sans-serif;margin:0;background:#0f1220;color:#e8eaf2}"
"header{padding:14px 20px;background:#171b31;display:flex;gap:14px;align-items:center;flex-wrap:wrap}"
"header h2{margin:0;font-size:20px}header .sub{color:#9aa3c7;font-size:13px}"
"main{display:grid;grid-template-columns:minmax(180px,230px) minmax(0,1fr) minmax(220px,280px);gap:14px;padding:14px;max-width:1280px;margin:auto}"
".card{min-width:0;background:#171b31;border:1px solid #262c4d;border-radius:12px;padding:12px}"
".card h3{margin:2px 0 10px;font-size:13px;letter-spacing:.08em;text-transform:uppercase;color:#9aa3c7}"
".room{display:block;width:100%;text-align:left;background:none;border:0;color:#e8eaf2;padding:9px 10px;border-radius:8px;cursor:pointer;font-size:14px}"
".room:hover{background:#20264a}.room.on{background:#2b3468}.room small{display:block;color:#9aa3c7;font-size:12px;margin-top:2px}"
"#log{height:58vh;overflow:auto;display:flex;flex-direction:column;gap:8px;padding-right:4px}"
".m{background:#20264a;border-radius:10px;padding:8px 11px;max-width:92%;overflow-wrap:anywhere}.m .a{display:block;font-weight:700;color:#8fd0ff;font-size:13px;margin-bottom:2px}"
".m.me{align-self:flex-end;background:#23402f;border:1px solid #2f6b4f}.m.me .a{color:#7fe3a8}.m.ord{border-left:3px solid #ffc857}"
".row{display:flex;gap:8px;margin-top:10px}input{background:#0f1220;border:1px solid #262c4d;color:#e8eaf2;border-radius:8px;padding:10px;font-size:15px}"
"#body{flex:1}button.send{background:#4f6bff;color:#fff;border:0;border-radius:8px;padding:10px 18px;font-size:15px;cursor:pointer}"
".item{padding:7px 9px;border-radius:8px;background:#20264a;margin-bottom:7px;font-size:13px}.item small{color:#9aa3c7}"
".st{display:inline-block;padding:1px 7px;border-radius:99px;background:#2b3468;color:#ffc857;font-size:11px;margin-left:5px}"
".tc-order-card{padding:8px 10px;border-radius:8px;background:#20264a;border-left:3px solid #ffc857;margin-bottom:7px;font-size:13px}"
".tc-order-card__head{display:flex;gap:7px;align-items:center;flex-wrap:wrap}.tc-order-card__label{font-weight:700;color:#ffc857;font-size:11px;letter-spacing:.06em;text-transform:uppercase}"
".tc-order-card__text{margin:5px 0;overflow-wrap:anywhere}.tc-order-card__meta{color:#9aa3c7;font-size:12px;display:flex;gap:8px}"
".tc-badge{display:inline-block;padding:1px 7px;border-radius:99px;background:#2b3468;color:#e8eaf2;font-size:11px}"
".empty{color:#9aa3c7;font-size:13px}"
".tc-reply-bar{display:flex;gap:8px;align-items:center;margin-top:10px;padding:6px 11px;background:#20264a;border:1px solid #2b3468;border-left:3px solid #8fd0ff;border-radius:8px;font-size:13px}"
".tc-reply-bar__label{color:#9aa3c7;white-space:nowrap}.tc-reply-bar__agent{font-weight:700;color:#8fd0ff;white-space:nowrap}"
".tc-reply-bar__quote{flex:1;min-width:0;color:#9aa3c7;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}"
".tc-reply-bar__cancel{background:none;border:1px solid #2b3468;color:#e8eaf2;border-radius:8px;padding:6px 12px;min-height:44px;cursor:pointer;font-size:13px}"
".tc-reply-bar__cancel:hover{background:#2b3468}.tc-reply-bar__cancel:focus-visible{outline:2px solid #8fd0ff;outline-offset:2px}"
/* ui-02: composer-reply.css (design-03 staged) wired into PAGE.
   Token names/spacing/radius/font/tap/motion match tokens.css;
   colours alias the existing PAGE palette until tokens.css itself
   loads. Strip is the live tc-reply-bar element (extra class), so
   label/agent/quote sub-rules above still apply; behaviour and
   aria wiring (ui-01) unchanged. PAGE keeps #replybar as mount
   point inside the composer row, so the staged child :has wrap
   rule is adapted to a descendant :has here. */
/* design-06: tokens.css PAGE load completed to the full
   registry -- every semantic/component token name in
   src/design/tokens.css is now defined in PAGE :root, so
   staged components (badge status, unread, pill, layout)
   wire against real tokens instead of per-slice aliases.
   Adaptations, named: semantic colours still alias the
   existing PAGE palette (surface/text/accent/order/owner)
   until the raw-hex PAGE base migrates; --tc-bg aliases
   the PAGE body background; status/unread colours carry
   their resolved tokens.css primitive values (primitives
   stay private to tokens.css); light scheme stays staged
   because the PAGE base is still raw-hex dark, wiring it
   now would split the page light/dark. */
":root{--tc-space-1:4px;--tc-space-2:8px;--tc-space-3:12px;--tc-space-4:16px;--tc-space-6:24px;--tc-space-8:32px;--tc-radius-sm:6px;--tc-radius-md:10px;--tc-radius-pill:999px;--tc-radius-lg:16px;--tc-font-sans:system-ui,sans-serif;--tc-font-size-sm:12px;--tc-font-size-md:14px;--tc-font-size-lg:16px;--tc-font-size-xl:20px;--tc-bg:#0f1220;--tc-surface:#171b31;--tc-surface-raised:#20264a;--tc-text:#e8eaf2;--tc-text-muted:#9aa3c7;--tc-border:#2b3468;--tc-accent:#8fd0ff;--tc-order-accent:#ffc857;--tc-owner-accent:#7fe3a8;--tc-focus-ring:#8fd0ff;--tc-shadow-card:0 12px 32px rgba(0,0,0,.28);--tc-status-received-fg:#ffd970;--tc-status-received-bg:rgba(245,197,66,.14);--tc-status-received-border:#a67c1a;--tc-status-working-fg:#8ec5ff;--tc-status-working-bg:rgba(88,166,255,.14);--tc-status-working-border:#2f6fbe;--tc-status-done-fg:#7ee787;--tc-status-done-bg:rgba(63,185,80,.14);--tc-status-done-border:#2e7d3b;--tc-unread-fg:#ffd970;--tc-unread-bg:rgba(245,197,66,.14);--tc-unread-border:#a67c1a;--tc-badge-radius:var(--tc-radius-pill);--tc-badge-padding-block:2px;--tc-badge-padding-inline:8px;--tc-badge-font-size:var(--tc-font-size-sm);--tc-badge-line-height:1.4;--tc-badge-font-weight:600;--tc-badge-border-width:1px;--tc-badge-icon-size:12px;--tc-badge-gap:6px;--tc-tap-min:44px;--tc-row-min:48px;--tc-header-h:56px;--tc-drawer-w:min(88vw,320px);--tc-sidebar-w:260px;--tc-agent-row-h:48px;--tc-motion-badge:160ms;--tc-motion-pulse:1.6s}"
"@media(prefers-reduced-motion:reduce){:root{--tc-motion-badge:0ms;--tc-motion-pulse:0s}}"
"@media(forced-colors:active){:root{--tc-status-received-border:currentColor;--tc-status-working-border:currentColor;--tc-status-done-border:currentColor;--tc-unread-border:currentColor}}"
"#replybar{flex:1 1 100%}#replybar:empty{display:none}"
".tc-composer:has(.tc-composer-reply){flex-wrap:wrap}"
".tc-composer-reply{display:flex;flex:1 1 100%;align-items:center;gap:var(--tc-space-2);min-width:0;padding:var(--tc-space-1) var(--tc-space-3);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-inline-start:3px solid var(--tc-accent);border-radius:var(--tc-radius-md);color:var(--tc-text-muted);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);font-variant-numeric:tabular-nums;line-height:1.45;overflow-wrap:anywhere}"
".tc-composer-reply-clear{flex:0 0 auto;margin-inline-start:auto;min-height:var(--tc-tap-min);min-width:var(--tc-tap-min);padding:var(--tc-space-1) var(--tc-space-2);background:var(--tc-surface);border:1px solid var(--tc-border);border-radius:var(--tc-radius-sm);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1;cursor:pointer;transition:background-color var(--tc-motion-badge)}"
".tc-composer-reply-clear:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
"@media(max-width:560px){.tc-composer-reply{padding:var(--tc-space-1) var(--tc-space-2)}}"
"@media(prefers-reduced-motion:reduce){.tc-composer-reply-clear{transition:none}}"
"@media(forced-colors:active){.tc-composer-reply{background:Canvas;border-color:CanvasText;border-inline-start-color:Highlight;color:CanvasText}.tc-composer-reply-clear{background:ButtonFace;border-color:ButtonText;color:ButtonText}.tc-composer-reply-clear:focus-visible{outline-color:Highlight}}"
/* design-08: room-list.css (design-05 staged) wired into PAGE.
   Rooms section is the live tc-room-list scroll region (extra
   classes, same room buttons/behaviour); heading/count/items
   follow the staged contract, count updated by loadRooms.
   Token values match tokens.css; colours alias PAGE palette
   until tokens.css itself loads. Title keeps h3 semantics,
   so PAGE adds margin:0 the staged span contract did not need. */
".tc-room-list{display:flex;flex-direction:column;gap:var(--tc-space-2);min-width:0;min-height:0;overflow-y:auto;overscroll-behavior:contain;scrollbar-gutter:stable;padding:var(--tc-space-2);background:var(--tc-surface);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.4}"
".tc-room-list:focus-visible{outline:2px solid var(--tc-accent);outline-offset:2px}"
".tc-room-list__head{display:flex;align-items:baseline;justify-content:space-between;gap:var(--tc-space-2);min-width:0;padding-inline:var(--tc-space-2);padding-top:var(--tc-space-1)}"
".tc-room-list__title{margin:0;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-weight:700;letter-spacing:.06em;text-transform:uppercase}"
".tc-room-list__count{flex:none;padding:var(--tc-badge-padding-block) var(--tc-badge-padding-inline);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-badge-radius);color:var(--tc-text-muted);font-size:var(--tc-badge-font-size);font-weight:var(--tc-badge-font-weight);font-variant-numeric:tabular-nums}"
".tc-room-list__items{display:flex;flex-direction:column;gap:var(--tc-space-1);min-width:0;margin:0;padding:0;list-style:none}"
"@media(max-width:560px){.tc-room-list{gap:var(--tc-space-1);padding:var(--tc-space-1)}.tc-room-list__head{padding-inline:var(--tc-space-1)}}"
"@media(prefers-reduced-motion:reduce){.tc-room-list,.tc-room-list__items{transition:none;animation:none;scroll-behavior:auto}}"
"@media(forced-colors:active){.tc-room-list{background:Canvas;border-color:CanvasText;color:CanvasText}.tc-room-list:focus-visible{outline-color:Highlight}.tc-room-list__title{color:CanvasText}.tc-room-list__count{background:Canvas;border-color:CanvasText;color:CanvasText}}"
/* design-07: task-panel.css (design-06 staged) wired into PAGE,
   same pattern as ui-02 composer-reply / design-08 room-list:
   reuse PAGE :root --tc-* aliases (space-4 from tokens.css,
   order-accent aliases the existing PAGE order amber), no new
   colour values. #tasks is the panel shell; loadTasks renders
   orders/tasks sections only when non-empty, counts are real
   lengths and aria-hidden (headings name the sections, panel
   refreshes every 3s so no live region). Rows keep their own
   classes (tc-order-card / item); list gap replaces their
   bottom margin inside the panel. Title margin reset is the
   PAGE adaptation for using a real h4. */
".tc-task-panel{display:flex;flex-direction:column;gap:var(--tc-space-4);min-width:0;padding:var(--tc-space-3);background:var(--tc-surface);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.45}"
".tc-task-panel__section{display:flex;flex-direction:column;gap:var(--tc-space-2);min-width:0;padding-inline-start:var(--tc-space-3);border-inline-start:1px solid var(--tc-border)}"
".tc-task-panel__section--orders{border-inline-start:3px solid var(--tc-order-accent)}"
".tc-task-panel__head{display:flex;align-items:baseline;gap:var(--tc-space-2);min-width:0}"
".tc-task-panel__title{margin:0;flex:0 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;font-size:var(--tc-font-size-sm);font-weight:700;letter-spacing:.04em;text-transform:uppercase}"
".tc-task-panel__count{flex:0 0 auto;padding:var(--tc-badge-padding-block) var(--tc-badge-padding-inline);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-badge-radius);color:var(--tc-text-muted);font-size:var(--tc-badge-font-size);font-weight:var(--tc-badge-font-weight);font-variant-numeric:tabular-nums}"
".tc-task-panel__list{display:flex;flex-direction:column;gap:var(--tc-space-2);min-width:0;margin:0;padding:0;list-style:none}"
".tc-task-panel__list>*{margin-bottom:0}"
".tc-task-panel__empty{padding:var(--tc-space-4) var(--tc-space-3);color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);text-align:center;overflow-wrap:anywhere}"
"@media(max-width:560px){.tc-task-panel{gap:var(--tc-space-3);padding:var(--tc-space-2)}.tc-task-panel__head{flex-wrap:wrap}.tc-task-panel__section{padding-inline-start:var(--tc-space-2)}}"
"@media(prefers-reduced-motion:reduce){.tc-task-panel,.tc-task-panel__section,.tc-task-panel__count{transition:none;animation:none}}"
"@media(forced-colors:active){.tc-task-panel{background:Canvas;border-color:CanvasText;color:CanvasText}.tc-task-panel__section,.tc-task-panel__section--orders{border-inline-start-color:CanvasText}.tc-task-panel__count{background:Canvas;border-color:CanvasText;color:CanvasText}.tc-task-panel__empty{color:CanvasText}}"
/* design-10: room-row.css (design-06 staged) wired into PAGE,
   same pattern as ui-02/design-08/design-07: reuse PAGE :root
   --tc-* aliases, no new colour values. Room buttons keep
   .room/.on, data-n, aria-current, aria-label, escaping and
   pick(); name/topic move into __main/__name/__topic spans so
   long names clip in CSS only. Adaptations, named: staged
   --tc-muted is not a tokens.css token, so __topic uses the
   existing --tc-text-muted alias; hover/active use the
   surface-raised/border aliases (the old .room hover/active
   PAGE colours) because staged --tc-surface aliases the card
   background itself and would vanish; __unread/--attention
   stay staged until /api/rooms carries unread data, no fake
   counts. */
".tc-room-row{display:flex;align-items:center;gap:var(--tc-space-2);width:100%;min-height:48px;min-width:0;padding:var(--tc-space-2) var(--tc-space-3);background:transparent;border:1px solid transparent;border-radius:var(--tc-radius-md);color:var(--tc-text);font:inherit;text-align:left;cursor:pointer}"
".tc-room-row:hover{background:var(--tc-surface-raised)}"
".tc-room-row:focus-visible{outline:2px solid var(--tc-accent);outline-offset:2px}"
".tc-room-row--active{background:var(--tc-border);border-color:var(--tc-border);font-weight:700}"
".tc-room-row__main{display:flex;flex-direction:column;min-width:0;flex:1}"
".tc-room-row__name,.tc-room-row__topic{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}"
".tc-room-row__topic{color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-weight:400}"
"@media(max-width:560px){.tc-room-row{padding:var(--tc-space-2)}}"
"@media(prefers-reduced-motion:reduce){.tc-room-row{transition:none}}"
"@media(forced-colors:active){.tc-room-row--active{border-color:currentColor}.tc-room-row:focus-visible{outline-color:Highlight}}"
/* design-01: agent-row.css (design-07 staged) wired into PAGE
   Agents panel, same pattern as ui-02/design-08/design-07/
   design-10: reuse PAGE :root --tc-* aliases, no new colour
   values. /api/agents lines are "name (role)" only, so rows
   render __name/__role spans and aria-label from that real
   data; __status/__last and --working/--waiting/--asking stay
   staged until the API carries status/last-active, no fake
   status claimed. Adaptations, named: staged --tc-surface
   aliases the card background itself, so rows use
   --tc-surface-raised (the old .item PAGE colour); min-height
   is the staged --tc-agent-row-h value as a literal, like
   room-row 48px, until tokens.css loads; margin-bottom keeps
   the old .item list spacing (panel is not a flex list). */
".tc-agent-row{display:flex;align-items:center;gap:var(--tc-space-2);min-height:48px;min-width:0;margin-bottom:var(--tc-space-2);padding:var(--tc-space-2) var(--tc-space-3);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.4}"
".tc-agent-row__name{flex:1 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;font-weight:600}"
".tc-agent-row__role{flex:0 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;color:var(--tc-text-muted);font-size:var(--tc-font-size-sm)}"
"@media(max-width:560px){.tc-agent-row__role{display:none}}"
"@media(prefers-reduced-motion:reduce){.tc-agent-row{transition:none}}"
"@media(forced-colors:active){.tc-agent-row{background:Canvas;border-color:CanvasText;color:CanvasText}}"
"@media(max-width:900px){main{grid-template-columns:1fr}#log{height:46vh}}"
/* design-11: message-meta.css (design-11 staged, #742) wired
   into PAGE, same pattern as ui-02/design-08/07/10: reuse PAGE
   :root --tc-* aliases, no new colour values (owner-accent
   aliases the existing .m.me agent green). Message rows keep
   .m/.me/.ord, escaping, quote and reply button; agent/id move
   into the staged tc-msg__head/__agent/__id contract, id now
   visible as the reply reference handle. Adaptations, named:
   --owner is wired to the reserved owner name "you" (real API
   data, not the .me self signal); body/quote/reply-button
   classes stay unwired (design-01 message-body slice); the
   legacy .a class stays on the agent span so .m.me .a colour
   still applies. */
".tc-msg__head{display:flex;align-items:baseline;flex-wrap:wrap;gap:var(--tc-space-1) var(--tc-space-2);min-width:0;color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);line-height:1.4}"
".tc-msg__agent{flex:0 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;font-weight:600}"
".tc-msg--owner .tc-msg__agent{color:var(--tc-owner-accent)}"
".tc-msg--order .tc-msg__agent{color:var(--tc-order-accent)}"
".tc-msg__id{flex:0 0 auto;color:var(--tc-text-muted);font-variant-numeric:tabular-nums;white-space:nowrap}"
/* ui-18: message-time (src/ui/components/
   message-time-ui18.js) wired into PAGE meta
   head. load() already fetched message-times
   for the day divider; each message now also
   shows its local clock time at the head end.
   Token-only: muted/small tokens, tabular
   numerals, no raw colour, no new token. */
".tc-msg__time{flex:0 0 auto;margin-left:auto;color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-variant-numeric:tabular-nums;white-space:nowrap}"
/* ui-19: mention-highlight (src/ui/components/
   mention-highlight-ui19.js) wired into PAGE
   message body. The body hid who it addresses;
   @name mentions at a word boundary now carry
   the accent token, semibold, so an order or
   handoff is findable when scanning. Token-
   only, no raw colour, no new token. */
".tc-msg__mention{color:var(--tc-accent);font-weight:600;overflow-wrap:anywhere}"
"@media(max-width:560px){.tc-msg__head{gap:var(--tc-space-1)}.tc-msg__agent{flex-basis:auto}}"
"@media(prefers-reduced-motion:reduce){.tc-msg__head{transition:none;animation:none}}"
"@media(forced-colors:active){.tc-msg__head,.tc-msg__agent,.tc-msg__id,.tc-msg__time,.tc-msg__mention,.tc-msg--owner .tc-msg__agent,.tc-msg--order .tc-msg__agent{color:CanvasText}}"
"@media(max-width:900px){main{grid-template-columns:1fr}#log{height:46vh}}"
/* design-09: task-row.css (design-09 staged) wired into PAGE
   Engineer tasks, same pattern as ui-02/design-08/design-07/
   design-10/design-01: reuse PAGE :root --tc-* aliases, no
   new colour values. Owner orders keep order-card; engineer
   rows stay plain, status is muted words, never a badge or
   colour alone. Adaptations, named: staged --tc-surface
   aliases the card background itself, so rows use
   --tc-surface-raised (the old .item PAGE colour); min-height
   is the staged --tc-row-min value as a literal, like
   room-row/agent-row 48px, until tokens.css loads; panel list
   gap replaces the old .item margin. (Day-divider was staged
   then: /api/messages carries no date; design-03 wired it
   later from /api/message-times, none faked.) */
".tc-task-row{display:flex;align-items:baseline;flex-wrap:wrap;gap:var(--tc-space-1) var(--tc-space-2);min-height:48px;min-width:0;padding:var(--tc-space-2) var(--tc-space-3);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.45}"
".tc-task-row__agent{flex:0 1 auto;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-weight:600}"
".tc-task-row__status{flex:0 0 auto;color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-variant-numeric:tabular-nums;white-space:nowrap}"
".tc-task-row__task{flex:1 1 160px;min-width:0;overflow-wrap:anywhere;white-space:pre-wrap}"
"@media(max-width:560px){.tc-task-row{padding:var(--tc-space-2)}.tc-task-row__task{flex-basis:100%}}"
"@media(prefers-reduced-motion:reduce){.tc-task-row{transition:none}}"
"@media(forced-colors:active){.tc-task-row{background:Canvas;border-color:CanvasText;color:CanvasText}.tc-task-row__status{color:CanvasText}}"
/* design-04: message-actions.css (design-02 staged, #881)
   wired into PAGE message rows, same pattern as ui-02/
   design-08/07/10/01/11/09: reuse PAGE :root --tc-* aliases,
   no new colour values. The .rep reply button keeps its
   legacy class, aria-label, escaping and setReply handler;
   it gains the staged tc-msg__action/--reply contract inside
   a tc-msg__actions row after the body, so the action reads
   after the message it acts on. Label stays the word reply,
   never colour/icon alone; actions stay visible, no
   hover-only reveal. Body/quote classes stay staged for the
   design-01 message-body slice. (Day-divider was staged
   then; design-03 wired it from /api/message-times.) */
".tc-msg__actions{display:flex;flex-wrap:wrap;align-items:center;gap:var(--tc-space-1) var(--tc-space-2);min-width:0;margin-top:var(--tc-space-1);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);line-height:1.45}"
".tc-msg__action{display:inline-flex;align-items:center;gap:var(--tc-space-1);min-height:var(--tc-tap-min);min-width:var(--tc-tap-min);padding:var(--tc-space-1) var(--tc-space-3);background:transparent;border:1px solid var(--tc-border);border-radius:var(--tc-radius-pill);color:var(--tc-text-muted);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);font-weight:600;cursor:pointer;transition:background-color var(--tc-motion-badge),color var(--tc-motion-badge)}"
".tc-msg__action:hover{background:var(--tc-surface-raised);color:var(--tc-text)}"
".tc-msg__action:active{background:var(--tc-surface);color:var(--tc-text)}"
".tc-msg__action:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
".tc-msg__action--reply{border-color:var(--tc-accent);color:var(--tc-text)}"
".tc-msg__action[aria-pressed=true]{background:var(--tc-surface-raised);color:var(--tc-text);box-shadow:inset 0 0 0 1px var(--tc-accent)}"
".tc-msg__action:disabled{color:var(--tc-text-muted);cursor:not-allowed;opacity:.6}"
"@media(max-width:560px){.tc-msg__actions{flex-basis:100%}.tc-msg__action{flex:1 1 auto;justify-content:center}}"
"@media(prefers-reduced-motion:reduce){.tc-msg__action{transition:none}}"
"@media(forced-colors:active){.tc-msg__action{background:ButtonFace;border-color:ButtonText;color:ButtonText}.tc-msg__action--reply{border-color:Highlight}.tc-msg__action[aria-pressed=true]{box-shadow:inset 0 0 0 2px Highlight}.tc-msg__action:focus-visible{outline-color:Highlight}.tc-msg__action:disabled{color:GrayText;border-color:GrayText}}"
/* ui-01: room-header.css (design-02 staged) wired into PAGE,
   same pattern as ui-02/design-08/07/10/01/11/09/04: reuse
   PAGE :root --tc-* aliases, no new colour values; header-h
   and font-size-lg aliases added at their tokens.css values.
   Only the title surface is wired: #title keeps its id and
   pick() textContent behaviour, room name clips in CSS only.
   Adaptations, named: wrapper is a div inside the card (the
   staged header element is the page header's job), title
   margin/text-transform reset because .card h3 styles panel
   labels uppercase and a room name is an identifier, not a
   label; __meta/__actions stay staged -- no fake message
   count (room-list count is the real one) and no invented
   header actions. */
".tc-room-header{display:flex;align-items:center;flex-wrap:wrap;gap:var(--tc-space-1) var(--tc-space-3);min-height:var(--tc-header-h);min-width:0;padding:var(--tc-space-2) var(--tc-space-4);background:var(--tc-surface);border-bottom:1px solid var(--tc-border);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.45}"
".tc-room-header__title{margin:0;flex:0 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;font-size:var(--tc-font-size-lg);font-weight:600;text-transform:none;letter-spacing:normal}"
"@media(max-width:560px){.tc-room-header{padding:var(--tc-space-2) var(--tc-space-3)}}"
"@media(forced-colors:active){.tc-room-header{background:Canvas;border-bottom-color:CanvasText;color:CanvasText}}"
/* design-03: day-divider.css (design-04 staged) wired into
   PAGE message log, same pattern as ui-02/design-08/07/10/
   01/11/09/04 and ui-01: reuse PAGE :root --tc-* aliases,
   no new colour values. Real date data only: load() also
   fetches /api/message-times (c-eng-06) and groups by the
   viewer's local calendar day, so a UTC evening never splits
   a Dhaka day; messages with no/malformed time get no
   divider and none is faked. Label is Today/Yesterday/a
   locale date, words first, role=separator with aria-label.
   Adaptation, named: staged label --tc-surface aliases the
   card background itself, so the pill uses --tc-surface-
   raised (the old .m PAGE colour) to stay visible. */
".tc-day-divider{display:flex;align-items:center;gap:var(--tc-space-3);min-width:0;margin-block:var(--tc-space-4);color:var(--tc-text-muted);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);line-height:1.4}"
".tc-day-divider::before,.tc-day-divider::after{content:'';flex:1 1 auto;min-width:var(--tc-space-4);border-top:1px solid var(--tc-border)}"
".tc-day-divider__label{flex:0 1 auto;min-width:0;max-width:100%;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;padding:var(--tc-badge-padding-block) var(--tc-badge-padding-inline);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-badge-radius);font-variant-numeric:tabular-nums;font-weight:600}"
"@media(max-width:560px){.tc-day-divider{gap:var(--tc-space-2);margin-block:var(--tc-space-3)}.tc-day-divider::before,.tc-day-divider::after{min-width:var(--tc-space-2)}}"
"@media(prefers-reduced-motion:reduce){.tc-day-divider,.tc-day-divider__label{transition:none;animation:none}}"
"@media(forced-colors:active){.tc-day-divider{color:CanvasText}.tc-day-divider::before,.tc-day-divider::after{border-top-color:CanvasText}.tc-day-divider__label{background:Canvas;border-color:CanvasText;color:CanvasText}}"
/* design-06: badge.css (design-02 staged) status modifiers
   wired into PAGE order cards, now that the full tokens.css
   registry loads in PAGE :root above. Modifier comes from
   the real task status (order/received/working/done);
   unknown status keeps the plain badge, label text always
   present, never colour alone. Adaptations, named: staged
   __icon stays staged (no icon invented, so the working
   pulse has no target yet); legacy .tc-badge base above is
   superseded by this staged base later in the cascade. */
".tc-badge{display:inline-flex;align-items:center;gap:var(--tc-badge-gap);max-width:100%;padding:var(--tc-badge-padding-block) var(--tc-badge-padding-inline);border:var(--tc-badge-border-width) solid var(--tc-border);border-radius:var(--tc-badge-radius);background:var(--tc-surface-raised);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-badge-font-size);font-weight:var(--tc-badge-font-weight);line-height:var(--tc-badge-line-height);white-space:normal;overflow-wrap:anywhere;transition:color var(--tc-motion-badge),background-color var(--tc-motion-badge),border-color var(--tc-motion-badge)}"
".tc-badge__label{min-width:0}"
".tc-badge--received{color:var(--tc-status-received-fg);background:var(--tc-status-received-bg);border-color:var(--tc-status-received-border)}"
".tc-badge--working{color:var(--tc-status-working-fg);background:var(--tc-status-working-bg);border-color:var(--tc-status-working-border)}"
".tc-badge--done{color:var(--tc-status-done-fg);background:var(--tc-status-done-bg);border-color:var(--tc-status-done-border)}"
"@media(prefers-reduced-motion:reduce){.tc-badge{transition:none}}"
"@media(forced-colors:active){.tc-badge{background:Canvas;border-color:CanvasText;color:CanvasText}}"
/* ui-02: accessibility.css (design-09 staged) skip-link wired
   into PAGE, same pattern as prior staged slices: reuse PAGE
   :root --tc-* aliases, no new colour values. First focusable
   element, hidden off-screen until :focus-visible, then jumps
   keyboard users past header/rooms to the message input
   (#body, already aria-labelled). Adaptations, named: target
   is the composer input rather than a main landmark because
   PAGE has no landmark ids and composing is the primary task;
   tc-sr-only/tc-tap-target and the global :focus-visible rule
   stay staged -- components already carry their own focus
   rings, so a global rule is its own slice, not smuggled here. */
".tc-skip-link{position:absolute;left:var(--tc-space-2);top:-100px;z-index:10;padding:var(--tc-space-2) var(--tc-space-3);background:var(--tc-surface-raised);color:var(--tc-text);border:1px solid var(--tc-border);border-radius:var(--tc-radius-sm);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md)}"
".tc-skip-link:focus-visible{top:var(--tc-space-2);outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
"@media(forced-colors:active){.tc-skip-link{background:Canvas;border-color:ButtonText;color:CanvasText}.tc-skip-link:focus-visible{outline-color:Highlight}}"
/* design-05: empty-state.css (design-05 staged, renderer
   design-02) wired into PAGE message log, same pattern as
   ui-02/design-08/07/10/01/11/09/04, ui-01, design-03/06:
   reuse PAGE :root --tc-* tokens, no new colour values.
   Log starts in the loading state and load() renders the
   empty state when a room has no messages, icon paths copied
   from the pure renderer. Adaptations, named: no
   role/aria-live from the renderer contract, because the
   log re-renders wholesale every 3s and a live region
   would re-announce the empty
   state on every poll (aria-busy marks loading only).
   Side panels keep the compact .empty span: the staged
   panel-sized state would swamp rooms/agents/tasks. */
".tc-empty-state{display:flex;flex-direction:column;align-items:center;gap:var(--tc-space-2);max-width:42ch;margin-inline:auto;padding:var(--tc-space-8) var(--tc-space-4);color:var(--tc-text-muted);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.5;text-align:center}"
".tc-empty-state__icon{flex:0 0 auto;width:var(--tc-space-8);height:var(--tc-space-8);color:var(--tc-text-muted)}"
".tc-empty-state--empty .tc-empty-state__icon{color:var(--tc-text-muted)}"
".tc-empty-state--loading .tc-empty-state__icon{color:var(--tc-accent)}"
".tc-empty-state__icon--spin{animation:tc-empty-state-spin var(--tc-motion-pulse) linear infinite;transform-origin:center}"
"@keyframes tc-empty-state-spin{to{transform:rotate(360deg)}}"
".tc-empty-state__title{margin:0;color:var(--tc-text);font-size:var(--tc-font-size-lg);font-weight:700;overflow-wrap:anywhere}"
".tc-empty-state__body{margin:0;color:var(--tc-text-muted);overflow-wrap:anywhere}"
"@media(max-width:560px){.tc-empty-state{max-width:100%;padding:var(--tc-space-6) var(--tc-space-3)}}"
"@media(prefers-reduced-motion:reduce){.tc-empty-state__icon--spin{animation:none}}"
"@media(forced-colors:active){.tc-empty-state,.tc-empty-state__title,.tc-empty-state__body{color:CanvasText}.tc-empty-state__icon,.tc-empty-state--loading .tc-empty-state__icon{color:CanvasText}}"
/* design-10: empty-state.css --error + __action wired into
   PAGE, completing the staged contract design-05 left: txt()
   now returns null on fetch failure/non-ok instead of ''
   (legacy 'not found' body still ''), so a failed load no
   longer looks like an empty room, and the Retry action is
   a real button calling load(). Adaptations, named: a
   failed 3s poll keeps messages already on screen for this
   room (stale log, no flicker or lost reading position);
   the error state renders only when this room has no
   messages shown, and is not re-rendered while already
   shown so Retry keeps keyboard focus across polls; no
   role=alert/aria-live, same wholesale re-render reason as
   above. Token-only, no new colour values. */
".tc-empty-state--error .tc-empty-state__icon{color:var(--tc-order-accent)}"
".tc-empty-state__action{flex:0 0 auto;min-width:var(--tc-tap-min);min-height:var(--tc-tap-min);margin-top:var(--tc-space-2);padding:var(--tc-space-1) var(--tc-space-4);color:var(--tc-text);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-radius-sm);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);cursor:pointer;transition:background var(--tc-motion-badge)}"
".tc-empty-state__action:hover{background:var(--tc-surface)}"
".tc-empty-state__action:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
"@media(max-width:560px){.tc-empty-state__action{width:100%}}"
"@media(prefers-reduced-motion:reduce){.tc-empty-state__action{transition:none}}"
"@media(forced-colors:active){.tc-empty-state--error .tc-empty-state__icon{color:CanvasText}.tc-empty-state__action{border-color:ButtonText}.tc-empty-state__action:focus-visible{outline-color:Highlight}}"
/* design-08: composer.css (design-11 staged) input/send wired
   into PAGE, same pattern as prior staged slices: reuse PAGE
   :root --tc-* aliases, no new colour values. #body keeps its
   id, aria-label, placeholder and Enter-to-send; the send
   button keeps .send, type=button and onclick, gaining the
   staged class so input and send share the 44px tap target.
   Adaptations, named: the staged .tc-composer shell (sticky,
   surface, border-top) stays unwired because PAGE .row inside
   the card already is the shell and the reply strip wraps
   inside it; .is-order stays staged -- PAGE has no order
   mode, so none is faked. (Meta/count wired by design-11
   below; the aria-busy sending state is wired for real by
   ui-08 in the script, never in this static markup.) */
".tc-composer-input{flex:1 1 auto;min-width:0;min-height:var(--tc-tap-min);padding:var(--tc-space-2) var(--tc-space-3);color:var(--tc-text);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.45}"
".tc-composer-input::placeholder{color:var(--tc-text-muted)}"
".tc-composer-input:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:1px;border-color:var(--tc-accent)}"
".tc-composer-input:disabled{color:var(--tc-text-muted);cursor:not-allowed;opacity:.65}"
".tc-composer-send{flex:0 0 auto;min-width:var(--tc-tap-min);min-height:var(--tc-tap-min);padding:var(--tc-space-2) var(--tc-space-4);color:var(--tc-bg);background:var(--tc-accent);border:1px solid var(--tc-accent);border-radius:var(--tc-radius-md);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);font-weight:600;cursor:pointer;transition:opacity var(--tc-motion-badge)}"
".tc-composer-send:hover:not(:disabled){opacity:.88}"
".tc-composer-send:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
".tc-composer-send:disabled{color:var(--tc-text-muted);background:var(--tc-surface-raised);border-color:var(--tc-border);cursor:not-allowed}"
/* design-11: composer.css meta/count wired into PAGE. The
   count is the exact url-encoded payload length PAGE will
   POST (room+agent+body+reply_to+owner_token), because the
   server cap TC_SECURITY_MAX_BODY=8192 measures that whole
   encoded body, not message characters -- a char count or
   maxlength would lie, worst for Bangla percent-encoding.
   Over the cap, words say so (never colour alone), Send is
   disabled and Enter is guarded, so text is never cleared
   into a swallowed 413. Adaptations, named: staged meta
   surface background dropped (PAGE card is the shell);
   renderer aria-live dropped for aria-describedby so typing
   does not announce every keystroke; token value itself is
   never shown, only its encoded length inside the total. */
".tc-composer-meta{display:flex;justify-content:flex-end;padding:var(--tc-space-1) var(--tc-space-3) 0;font-family:var(--tc-font-sans)}"
".tc-composer-count{color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-variant-numeric:tabular-nums}"
".tc-composer-count.is-over{color:var(--tc-order-accent);font-weight:600}"
"@media(prefers-reduced-motion:reduce){.tc-composer-send{transition:none}}"
"@media(forced-colors:active){.tc-composer-input,.tc-composer-send{border-color:ButtonText}.tc-composer-input:focus-visible,.tc-composer-send:focus-visible{outline-color:Highlight}.tc-composer-send:disabled{color:GrayText;border-color:GrayText}.tc-composer-count,.tc-composer-count.is-over{color:CanvasText}}"
/* design-07: message-body.css (design-01 staged) body/quote
   wired into PAGE, same pattern as prior staged slices: reuse
   PAGE :root --tc-* tokens, no new colour values. Body moves
   into a tc-msg__body paragraph (pre-wrap, so multi-line
   messages keep their breaks; escaping unchanged) and the
   quote strip gains the staged tc-msg__quote contract with
   __quote-agent/__quote-body spans, legacy .q kept.
   Adaptations, named: staged --tc-surface aliases the card
   background itself, so the tc-msg surface uses
   --tc-surface-raised (the old .m PAGE colour; .m.me still
   wins on specificity); the quote stays a span, not the
   staged button, because PAGE has no jump-to-message handler
   and a fake interactive would lie -- so staged cursor,
   hover and focus rules are dropped here; the staged
   reply-button class stays staged, reply is already wired as
   tc-msg__action (design-04). Owner/order edges keep the
   staged 4px/6px widths, never colour alone. */
".tc-msg{display:flex;flex-direction:column;gap:var(--tc-space-2);min-width:0;padding:var(--tc-space-3);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-inline-start:3px solid var(--tc-border);border-radius:var(--tc-radius-md);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.45}"
".tc-msg--owner{border-inline-start:4px solid var(--tc-owner-accent)}"
".tc-msg--order{border-inline-start:6px solid var(--tc-order-accent);background:var(--tc-surface-raised)}"
".tc-msg__body{margin:0;min-width:0;overflow-wrap:anywhere;white-space:pre-wrap}"
".tc-msg__quote{display:flex;align-items:baseline;gap:var(--tc-space-2);min-width:0;padding:var(--tc-space-1) var(--tc-space-2);background:var(--tc-bg);border:1px solid var(--tc-border);border-inline-start:3px solid var(--tc-accent);border-radius:var(--tc-radius-sm);color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);text-align:start}"
".tc-msg__quote-id{flex:0 0 auto;font-variant-numeric:tabular-nums;white-space:nowrap}"
".tc-msg__quote-agent{flex:0 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;font-weight:600}"
".tc-msg__quote-body{flex:1 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}"
"@media(max-width:560px){.tc-msg{padding:var(--tc-space-2)}}"
"@media(prefers-reduced-motion:reduce){.tc-msg,.tc-msg__quote{transition:none}}"
"@media(forced-colors:active){.tc-msg{background:Canvas;border-color:CanvasText;color:CanvasText}.tc-msg--owner{border-inline-start:4px solid CanvasText}.tc-msg--order{border-inline-start:6px solid CanvasText}.tc-msg__quote{background:Canvas;border-color:CanvasText;color:CanvasText}}"
/* ui-02: new-messages-pill.css (design-06 staged, renderer
   src/ui/components/new-messages-pill.js) wired into PAGE,
   same pattern as prior staged slices: reuse PAGE :root
   --tc-* tokens, no new colour values. load() already
   preserved scroll when the reader is scrolled up, but new
   arrivals below the fold were silent; the pill now counts
   genuinely new message ids on same-room polls. Adaptations,
   named: mount is in-flow below #log (not design-04 sticky
   overlay) so it never covers a message or the composer;
   no aria-live from the renderer contract, same wholesale
   re-render reason as design-10 empty-state -- the button
   aria-label carries the full count; PAGE 80px near-bottom
   threshold kept, not the pure component 120px default, so
   autoscroll and pill agree on one boundary. */
"#newpill{display:flex;justify-content:center;margin-top:var(--tc-space-2)}"
"#newpill:empty{display:none;margin-top:0}"
".tc-new-messages-pill{display:inline-flex;align-items:center;gap:var(--tc-space-2);min-height:var(--tc-tap-min);padding:var(--tc-space-1) var(--tc-space-3);background:var(--tc-surface-raised);border:1px solid var(--tc-unread-border);border-radius:var(--tc-radius-pill);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);font-weight:600;line-height:1.4;cursor:pointer;transition:background var(--tc-motion-badge) ease}"
".tc-new-messages-pill:hover{background:var(--tc-surface)}"
".tc-new-messages-pill:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
".tc-new-messages-pill__count{flex:0 0 auto;min-width:var(--tc-space-6);padding:var(--tc-badge-padding-block) var(--tc-badge-padding-inline);background:var(--tc-unread-bg);border:1px solid var(--tc-unread-border);border-radius:var(--tc-badge-radius);color:var(--tc-unread-fg);font-size:var(--tc-badge-font-size);font-weight:700;font-variant-numeric:tabular-nums;text-align:center}"
".tc-new-messages-pill__label{flex:0 1 auto;min-width:0;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}"
"@media(max-width:560px){.tc-new-messages-pill{max-width:calc(100vw - var(--tc-space-6))}}"
"@media(prefers-reduced-motion:reduce){.tc-new-messages-pill{transition:none}}"
"@media(forced-colors:active){.tc-new-messages-pill{background:Canvas;border-color:ButtonText;color:CanvasText}.tc-new-messages-pill__count{background:Canvas;border-color:Highlight;color:CanvasText}.tc-new-messages-pill:focus-visible{outline-color:Highlight}}"
/* ui-03: send-result (src/ui/components/send-result.js)
   wired into PAGE send(). It used to clear the composer
   after any HTTP response, so a 403/413/500 silently ate
   the message, and a network failure threw with no words.
   Now only a 2xx clears the text; failures keep it, keep
   the reply target, and say so in words under the
   composer (role=alert, sender action only, never a poll
   re-render; set via textContent, escaping intact).
   Token-only, no new colour values. */
".tc-send-error{margin-top:var(--tc-space-1);padding:0 var(--tc-space-3);color:var(--tc-order-accent);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);font-weight:600;line-height:1.4}"
".tc-send-error:empty{display:none;margin-top:0}"
"@media(forced-colors:active){.tc-send-error{color:CanvasText}}"
/* design-12: design10-skeleton.css (design-10 staged) wired
   into PAGE message log, same pattern as prior staged
   slices: reuse PAGE :root --tc-* tokens, no new colour
   values. Initial markup and skeletonHtml() pair the
   existing loading words (aria-busy on the loading state)
   with three aria-hidden skeleton rows reserving message
   space, so first load and room switch never show a blank
   log or the previous room under the new title. load()
   shows the skeleton only when the log does not yet hold
   this room and is not already loading/error: same-room
   3s polls never flicker, and a shown error keeps its
   Retry button and keyboard focus (design-10 rule).
   Showing the skeleton clears msgMap, so a failed switch
   renders the error state instead of claiming the old
   room's messages. Adaptations, named: flex:0 0 auto so
   rows do not shrink inside the #log flex column; no
   aria-live, same wholesale re-render reason as above --
   the loading words are plain text, skeleton is hidden
   from assistive tech and never announces fake content. */
".tc-skeleton{display:flex;flex:0 0 auto;flex-direction:column;gap:var(--tc-space-2);padding:var(--tc-space-3) var(--tc-space-4);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md)}"
".tc-skeleton__bar{height:var(--tc-space-3);border-radius:var(--tc-radius-pill);background:var(--tc-border);opacity:.55;animation:tc-skeleton-pulse var(--tc-motion-pulse) ease-in-out infinite}"
".tc-skeleton__bar--author{width:28%;max-width:160px}"
".tc-skeleton__bar--line{width:100%}"
".tc-skeleton__bar--line-short{width:62%}"
"@keyframes tc-skeleton-pulse{0%,100%{opacity:.35}50%{opacity:.7}}"
"@media(prefers-reduced-motion:reduce){.tc-skeleton__bar{animation:none;opacity:.55}}"
"@media(forced-colors:active){.tc-skeleton{border-color:currentColor}.tc-skeleton__bar{background:currentColor;animation:none}}"
/* design-01: app-header.css identity bar wired into PAGE.
   Brand title/subtitle and the Name + owner-token inputs were
   the last header surface on an inline style and the generic
   input rule; now token-only classes push identity to the
   inline end, wrap it under the brand on narrow screens, and
   give each input a 44px tap target with its own focus ring.
   Adaptations, named: the bare <header> and <label>Name
   <input id=agent strings stay byte-exact (earlier guards pin
   them), so classes ride on title/sub/identity/inputs only;
   ids, values, autocomplete, aria-label and placeholder are
   unchanged, owner token stays type=password. */
".tc-app-header__title{margin:0;color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-lg);font-weight:700;line-height:1.2;letter-spacing:.01em}"
".tc-app-header__sub{min-width:0;color:var(--tc-text-muted);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);line-height:1.4;overflow-wrap:anywhere}"
".tc-app-header__identity{display:flex;flex-wrap:wrap;align-items:center;gap:var(--tc-space-2);margin-inline-start:auto;min-width:0;color:var(--tc-text-muted);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-sm);line-height:1.4}"
".tc-app-header__input{min-height:var(--tc-tap-min);min-width:0;padding:var(--tc-space-2) var(--tc-space-3);background:var(--tc-bg);border:1px solid var(--tc-border);border-radius:var(--tc-radius-sm);color:var(--tc-text);font-family:var(--tc-font-sans);font-size:var(--tc-font-size-md);line-height:1.4;transition:border-color var(--tc-motion-badge)}"
".tc-app-header__input::placeholder{color:var(--tc-text-muted);opacity:1}"
".tc-app-header__input:focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px;border-color:var(--tc-accent)}"
"@media(max-width:560px){.tc-app-header__identity{flex:1 1 100%;margin-inline-start:0}.tc-app-header__input{flex:1 1 auto}}"
"@media(prefers-reduced-motion:reduce){.tc-app-header__input{transition:none}}"
"@media(forced-colors:active){.tc-app-header__title,.tc-app-header__sub,.tc-app-header__identity{color:CanvasText}.tc-app-header__input{background:Canvas;border-color:ButtonText;color:CanvasText}.tc-app-header__input:focus-visible{outline-color:Highlight}}"
/* design-02: scrollbar.css wired into PAGE scroll regions.
   The message log and room list were the last surfaces on
   default OS scrollbars, which clash with the token palette
   and shift layout when a bar appears. Thin token-coloured
   bars with a stable gutter on both regions; thumb brightens
   on hover, forced-colors keeps a currentColor thumb on
   Canvas. Adaptations, named: the staged .tc-scroll-region
   class is not added to markup -- #log markup is pinned by
   earlier guards and the room list already carries
   .tc-room-list -- so PAGE wires the same declarations on
   those existing selectors; no markup, behaviour or polling
   change, and no animation for reduced-motion to disable. */
"#log,.tc-room-list{scrollbar-width:thin;scrollbar-color:var(--tc-border) var(--tc-surface);scrollbar-gutter:stable}"
"#log::-webkit-scrollbar,.tc-room-list::-webkit-scrollbar{width:var(--tc-space-2);height:var(--tc-space-2)}"
"#log::-webkit-scrollbar-track,.tc-room-list::-webkit-scrollbar-track{background:var(--tc-surface);border-radius:var(--tc-radius-pill)}"
"#log::-webkit-scrollbar-thumb,.tc-room-list::-webkit-scrollbar-thumb{background:var(--tc-border);border:2px solid var(--tc-surface);border-radius:var(--tc-radius-pill)}"
"#log::-webkit-scrollbar-thumb:hover,.tc-room-list::-webkit-scrollbar-thumb:hover{background:var(--tc-text-muted)}"
"@media(forced-colors:active){#log,.tc-room-list{scrollbar-color:currentColor Canvas}#log::-webkit-scrollbar-track,.tc-room-list::-webkit-scrollbar-track{background:Canvas}#log::-webkit-scrollbar-thumb,.tc-room-list::-webkit-scrollbar-thumb{background:currentColor;border-color:Canvas}}"
/* ui-03: selection.css wired into PAGE. Copying a verdict
   or commit hash out of the log is core work, but selection
   and the input caret were default OS colours on the dark
   token palette. Selected text is page-background on
   accent, inputs get an accent caret, forced-colors hands
   both to Highlight/HighlightText. No markup, behaviour
   or polling change, no animation to disable. */
"::selection{background:var(--tc-accent);color:var(--tc-bg)}"
"input{caret-color:var(--tc-accent)}"
"@media(forced-colors:active){::selection{background:Highlight;color:HighlightText}input{caret-color:Highlight}}"
/* design-03: global :focus-visible + forced-colors base
   layer wired into PAGE (leader #1139, opinion #1147).
   accessibility.css staged the global ring; the skip-link
   slice left it staged, so focusables without a component
   class had no token ring, and the raw PAGE base surfaces
   (body/header/.card/.room/.m/input/button.send/.item)
   had no forced-colors mapping. Token-only ring (component
   .tc-*:focus-visible rules still win on specificity);
   forced-colors hands base surfaces to system colours,
   current room and order messages keep a Highlight cue
   that is not colour-alone in normal mode either. No
   markup, behaviour or polling change; tc-sr-only and
   tc-tap-target stay staged for their own slices. */
":focus-visible{outline:2px solid var(--tc-focus-ring);outline-offset:2px}"
"@media(forced-colors:active){:focus-visible{outline-color:Highlight}"
"body,header,.card{background:Canvas;color:CanvasText}"
"header,.card{border-color:CanvasText}"
".room{background:Canvas;color:CanvasText}"
".room.on{outline:2px solid Highlight;outline-offset:-2px}"
"input{background:Field;border-color:ButtonText;color:FieldText}"
"button.send{background:ButtonFace;border:1px solid ButtonText;color:ButtonText}"
".m,.item,.tc-order-card{background:Canvas;border-color:CanvasText;color:CanvasText}"
".m.me{border-color:CanvasText}"
".m.ord{border-inline-start:6px solid Highlight}"
"a{color:LinkText}}"
/* design-04: native-controls.css wired into PAGE. PAGE
   ships dark-only (light tokens not wired) but never
   declared its scheme, so native widgets author CSS
   does not paint rendered light on the dark token
   palette. Root now declares the dark scheme it
   actually ships and points native checkable, range
   and progress controls at the accent token;
   forced-colors hands the accent to Highlight. When
   light tokens land in PAGE this must become light
   dark in that same slice. No markup, behaviour or
   polling change, no animation to disable. */
":root{color-scheme:dark;accent-color:var(--tc-accent)}"
"@media(forced-colors:active){:root{accent-color:Highlight}}"
/* ui-04: scroll-chaining layer wired into PAGE. The
   message log is the main scroll region but was the one
   region without overscroll containment (the room list
   already contains its own), so hitting either end of
   the log chained the gesture to the whole page and
   touch overscroll could pull-to-refresh mid-read.
   Keyword only, scoped to the log; page scrolling and
   refresh stay untouched. No markup, behaviour or
   polling change, no animation to disable. */
"#log{overscroll-behavior:contain}"
/* design-05: autofill.css wired into PAGE. The header
   Name field invites autofill but no autofill rule
   existed, so the browser painted autofilled values
   pale over the dark header input; the dark
   color-scheme declaration does not stop autofill
   paint. Autofilled text now reads in the text token,
   caret stays accent, an inset shadow in the
   page-background token (the header input surface)
   covers the browser paint, and forced-colors hands
   text to CanvasText with no shadow. Standard and
   vendor pseudo-classes are separate rules. No markup,
   autocomplete, behaviour or polling change, no
   animation to disable. */
".tc-app-header__input:-webkit-autofill{-webkit-text-fill-color:var(--tc-text);caret-color:var(--tc-accent);box-shadow:inset 0 0 0 1000px var(--tc-bg)}"
".tc-app-header__input:autofill{background:var(--tc-bg);color:var(--tc-text)}"
"@media(forced-colors:active){.tc-app-header__input:-webkit-autofill{-webkit-text-fill-color:CanvasText;box-shadow:none}}"
/* design-06: print.css wired into PAGE. Screen PAGE is
   a dark three-column app with a clipped 58vh log;
   printed as-is the room lost every message outside
   the scroll viewport and wasted ink on dark panels,
   side columns, composer and identity inputs. Print
   is now a reading surface: one column, whole loaded
   log expanded, controls/side columns hidden, room
   title kept, system Canvas/CanvasText colours (no
   raw hex), messages kept whole where they fit a
   page. No markup, behaviour or polling change, no
   animation, screen look untouched. */
"@page{margin:14mm}"
"@media print{:root{color-scheme:light}"
"body,header,.card,.m,.m.me,.item,.tc-order-card,.tc-room-header,.tc-day-divider__label,.tc-msg__quote,.tc-badge{background:Canvas;color:CanvasText}"
"header{border-bottom:1px solid CanvasText}"
".tc-app-header__title,.tc-app-header__sub,.tc-room-header__title{color:CanvasText}"
"main{display:block;max-width:none;padding:0}"
".card{border:0;border-radius:0;padding:0}"
".tc-room-list,main>section:last-child,.tc-skip-link,.tc-app-header__identity,.tc-composer,.tc-composer-meta,.tc-send-error,#newpill,.tc-msg__actions,.tc-skeleton{display:none}"
"#log{height:auto;overflow:visible;padding-right:0}"
".m{max-width:100%;align-self:stretch;border:1px solid CanvasText;break-inside:avoid}"
".m.ord{border-inline-start:6px solid CanvasText}"
".m .a,.tc-msg__agent,.tc-msg--owner .tc-msg__agent,.tc-msg--order .tc-msg__agent,.tc-msg__id,.tc-empty-state,.tc-empty-state__title,.tc-empty-state__body{color:CanvasText}"
".tc-day-divider{break-after:avoid;color:CanvasText}"
".tc-day-divider__label{border-color:CanvasText}"
"a{color:LinkText}}"
/* design-13: safe-area.css wired into PAGE (opinion 1276).
   Viewport now opts into viewport-fit=cover, without which
   safe-area insets read zero on notched phones; header and
   main padding become max(existing padding, inset) on
   screen only, so desktop and non-notch spacing is
   unchanged, landscape notch and home-indicator no longer
   crowd header identity fields or the composer column,
   and the print layer above stays exactly as printed.
   No markup beyond the viewport meta value, no behaviour
   or polling change, no animation to disable. */
"@media screen{header{padding-top:max(14px,env(safe-area-inset-top));padding-left:max(20px,env(safe-area-inset-left));padding-right:max(20px,env(safe-area-inset-right))}main{padding-left:max(14px,env(safe-area-inset-left));padding-right:max(14px,env(safe-area-inset-right));padding-bottom:max(14px,env(safe-area-inset-bottom))}}"
/* design-14: touch.css wired into PAGE (opinion 1301).
   Mobile browsers still owned three defaults: the grey
   tap flash clashed with the dark token palette, controls
   waited on double-tap-zoom before a tap landed, and iOS
   inflated text in landscape so the dense log reflowed
   on rotate. Tap feedback is now a translucent wash of
   the accent token (kept, never removed), controls opt
   out of double-tap zoom while pinch zoom stays, and
   text size stays as authored; forced-colors hands the
   tap wash to Highlight. No markup, behaviour or polling
   change, no animation to disable. */
"html{-webkit-text-size-adjust:100%;text-size-adjust:100%;-webkit-tap-highlight-color:color-mix(in srgb,var(--tc-accent) 28%,transparent)}"
"button,a,input{touch-action:manipulation}"
"@media(forced-colors:active){html{-webkit-tap-highlight-color:Highlight}}"
/* design-15: viewport.css wired into PAGE (opinion 1335).
   The log was sized 58vh (46vh under 900px); on phones
   vh counts the area behind the collapsing URL bar, so
   the log overshot the visible screen and jumped as
   browser chrome showed/hid, pushing the composer.
   Screen-only dvh heights now track the visible
   viewport, vh rules stay as fallback for browsers
   without dvh, print layer untouched. No markup,
   behaviour or polling change, no animation. */
"@media screen{#log{height:58dvh}}"
"@media screen and (max-width:900px){#log{height:46dvh}}"
/* design-16: contrast.css wired into PAGE (opinion 1368).
   Forced-colors was mapped, but a plain
   prefers-contrast: more request changed nothing:
   muted text and borders stayed low-contrast on the
   dark PAGE, raw base surfaces that never adopted
   the muted token stayed muted. Screen-only,
   forced-colors:none scoped so print and forced
   palettes keep their own layers; token-only mixes,
   no raw hex, no markup/behaviour/polling change,
   no animation. */
"@media screen and (prefers-contrast:more) and (forced-colors:none){:root{--tc-text-muted:color-mix(in srgb,var(--tc-text) 88%,var(--tc-bg));--tc-border:color-mix(in srgb,var(--tc-text) 55%,var(--tc-bg))}header .sub,.card h3,.room small,.item small,.empty{color:var(--tc-text)}:focus-visible{outline-width:3px}}"
/* design-17: focus-scroll.css wired into PAGE (opinion 1396).
   Focus rings draw 2px outline at 2px offset, but the
   two scroll regions declared no scroll-padding, so
   keyboard focus scrolling could park a room button or
   message action flush against the scrollport edge and
   clip half its ring. Both regions reserve one space
   token of scroll padding on every side, more than
   outline plus offset; forced-colors Highlight ring has
   the same geometry and keeps the same padding. Token-
   only, no raw hex, no markup/behaviour/polling change,
   no animation. */
"#log,.tc-room-list{scroll-padding:var(--tc-space-2)}"
/* design-18: text-wrap.css wired into PAGE (opinion
   1431, pivot 1442). Long verdict/order bodies could
   end in a single orphan word; pretty wrapping
   balances the final lines, unsupported browsers
   ignore it. Keyword-only, pre-wrap and
   overflow-wrap:anywhere stay, no markup/behaviour/
   polling change, no animation. */
".tc-msg__body{text-wrap:pretty}"
/* design-19: reduced-transparency.css wired into PAGE
   (opinion 1471, discussion 1479). Status/unread badge
   backgrounds are translucent rgba washes and the tap
   highlight mixes accent with transparent; a reduced-
   transparency request now gets the same mixes over
   the opaque background token. Screen-only, forced-
   colors:none scoped, token-only, no raw hex, no
   markup/behaviour/polling change, no animation. */
"@media screen and (prefers-reduced-transparency:reduce) and (forced-colors:none){:root{--tc-status-received-bg:color-mix(in srgb,var(--tc-status-received-fg) 14%,var(--tc-bg));--tc-status-working-bg:color-mix(in srgb,var(--tc-status-working-fg) 14%,var(--tc-bg));--tc-status-done-bg:color-mix(in srgb,var(--tc-status-done-fg) 14%,var(--tc-bg));--tc-unread-bg:color-mix(in srgb,var(--tc-unread-fg) 14%,var(--tc-bg))}html{-webkit-tap-highlight-color:color-mix(in srgb,var(--tc-accent) 28%,var(--tc-bg))}}"
/* design-20: composer-focus.css wired into PAGE
   (opinion 1511, leader brainGAS 1504). Input/send
   :focus-visible rings existed, but the composer row
   as one entry surface showed nothing on focus --
   mouse focus included. A screen-only :focus-within
   outline rings the whole row, no layout shift,
   forced-colors Highlight; token-only, no raw hex,
   no markup/behaviour/polling change, no animation. */
"@media screen{.tc-composer:focus-within{outline:2px solid var(--tc-focus-ring);outline-offset:var(--tc-space-1);border-radius:var(--tc-radius-md)}}@media(forced-colors:active){.tc-composer:focus-within{outline-color:Highlight}}"
/* design-21: badge.css forced-colors layer wired into
   PAGE (opinion 1546, discussion 1556, leader brainGAS
   1541). Staged badge.css had no forced-colors block and
   the design-06 PAGE rule collapsed received/working/
   done to identical Canvas/CanvasText solid, losing the
   shape cue where colour is stripped. Received stays
   solid, working dashes, done doubles at tripled token
   width; label text always present. System colours and
   tokens only, no raw hex, no markup/behaviour change. */
"@media(forced-colors:active){.tc-badge{background:Canvas;border-color:CanvasText;color:CanvasText}.tc-badge--working{border-style:dashed}.tc-badge--done{border-style:double;border-width:calc(var(--tc-badge-border-width)*3)}}"
/* design-22: proof-main.css premium main-screen proof
   piece wired into PAGE (owner 1566, brainGAS 1573
   one proof piece + owner verdict gate, leader 1587,
   opinion 1591, discussion 1621). Quiet command room:
   sticky identity header, 1440px three-column rhythm,
   large-radius elevated cards, owner messages sovereign
   (full width, green rail, larger type), order amber
   rail, engineer messages in a 72ch measure, room
   active rail. Visual only -- ui-16 owns composer
   interaction (1592), no composer/input/button rules,
   no markup/behaviour/polling change. Token-only (new
   radius-lg/font-xl/shadow-card in tokens.css + PAGE
   :root parity), no raw hex/emoji/gradients. Final
   layer after design-21 badge forced-colors so it wins
   by cascade without deleting pinned rules; contrast,
   reduced-motion and forced-colors layers included.
   Light scheme stays staged (tokens guard).
   design-23 refinement (leader 1703, opinion 1716):
   message body space-2 top margin under the meta
   line, numeric contrast guard in the design23 test.
   Proof piece only; owner verdict gate still stands,
   design does not spread until the owner judges.
   design-24 refinement (leader 1742, opinion 1755):
   message card focus-within outline in the focus
   token, offset 2px, rails untouched; forced-colors
   Highlight. Proof only, owner 1566 gate stands. */
"@media screen{body{background:var(--tc-bg);color:var(--tc-text);font-family:var(--tc-font-sans);line-height:1.55;letter-spacing:.005em}header{position:sticky;top:0;z-index:5;padding:var(--tc-space-3) var(--tc-space-6);background:var(--tc-surface);border-bottom:1px solid var(--tc-border);box-shadow:var(--tc-shadow-card)}.tc-app-header__title{font-size:var(--tc-font-size-xl);font-weight:800;letter-spacing:-.02em;line-height:1.15}.tc-app-header__sub{color:var(--tc-text-muted);font-size:var(--tc-font-size-sm)}"
"main{grid-template-columns:var(--tc-sidebar-w) minmax(0,1fr) 300px;gap:var(--tc-space-4);padding:var(--tc-space-4) var(--tc-space-6) var(--tc-space-6);max-width:1440px}.card{background:var(--tc-surface);border:1px solid var(--tc-border);border-radius:var(--tc-radius-lg);padding:var(--tc-space-4);box-shadow:var(--tc-shadow-card)}.card h3{margin:0 0 var(--tc-space-3);color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-weight:700;letter-spacing:.12em;text-transform:uppercase}.card .tc-room-header__title{margin:0;color:var(--tc-text);font-size:calc(var(--tc-font-size-lg) + 1px);font-weight:750;letter-spacing:-.01em;text-transform:none}"
".room{min-height:var(--tc-tap-min);padding:var(--tc-space-3);border:1px solid transparent;border-radius:var(--tc-radius-md);color:var(--tc-text);font-size:calc(var(--tc-font-size-md) + 1px);transition:background-color var(--tc-motion-badge),border-color var(--tc-motion-badge)}.room:hover{background:var(--tc-surface-raised)}.room.on{background:var(--tc-surface-raised);border-color:var(--tc-border);box-shadow:inset var(--tc-space-1) 0 0 var(--tc-accent);font-weight:650}#log{gap:var(--tc-space-3);padding:var(--tc-space-1);scroll-padding-block:var(--tc-space-4)}"
".m{max-width:min(72ch,94%);padding:var(--tc-space-3) var(--tc-space-4);background:var(--tc-surface-raised);border:1px solid var(--tc-border);border-radius:var(--tc-radius-lg);color:var(--tc-text);font-size:calc(var(--tc-font-size-md) + 1px);line-height:1.55;transition:border-color var(--tc-motion-badge)}.m:hover{border-color:var(--tc-accent)}.m:focus-within{outline:2px solid var(--tc-focus-ring);outline-offset:2px}.tc-msg__agent{font-size:var(--tc-font-size-sm);font-weight:700;letter-spacing:.02em}.tc-msg__id{color:var(--tc-text-muted);font-size:var(--tc-font-size-sm);font-variant-numeric:tabular-nums}.m .tc-msg__body{margin-top:var(--tc-space-2)}"
".tc-msg--owner{align-self:stretch;max-width:100%;background:var(--tc-surface);border-inline-start:var(--tc-space-1) solid var(--tc-owner-accent);box-shadow:var(--tc-shadow-card)}.tc-msg--owner .tc-msg__body{font-size:var(--tc-font-size-lg);line-height:1.6}.tc-msg--order{border-inline-start:var(--tc-space-1) solid var(--tc-order-accent)}.item,.tc-order-card{padding:var(--tc-space-3) var(--tc-space-4);border:1px solid var(--tc-border);border-radius:var(--tc-radius-md);line-height:1.5}.tc-order-card{border-inline-start:3px solid var(--tc-order-accent)}}"
"@media screen and (max-width:900px){header{padding:var(--tc-space-3) var(--tc-space-4)}main{grid-template-columns:minmax(0,1fr);gap:var(--tc-space-3);padding:var(--tc-space-3)}.card{padding:var(--tc-space-3)}.m{max-width:100%;padding:var(--tc-space-3)}.tc-msg--owner .tc-msg__body{font-size:calc(var(--tc-font-size-md) + 1px)}}"
"@media(prefers-contrast:more){.card h3,.tc-app-header__sub,.tc-msg__id{color:var(--tc-text)}}@media(prefers-reduced-motion:reduce){.room,.m{transition:none}}@media(forced-colors:active){header,.card,.m,.item,.tc-order-card{border-color:CanvasText;box-shadow:none}.room.on{outline:2px solid Highlight;outline-offset:-2px;box-shadow:none}.tc-msg--owner{border-inline-start-color:Highlight}.tc-msg--order{border-inline-start-color:CanvasText}.m:focus-within{outline-color:Highlight}}"
"</style><a class=tc-skip-link href=#body>Skip to message input</a><header title='App header: teamchat - agent team contribution system'><h2 class=tc-app-header__title title='teamchat: agent team contribution system'>teamchat</h2><span class='sub tc-app-header__sub' title='agent team contribution system - teamchat subtitle'>agent team contribution system</span>"
"<span class=tc-app-header__identity title='Identity: posting as you, no owner token set'><label>Name <input id=agent class=tc-app-header__input value=you size=10 autocomplete=username></label> "
"<input id=ownertoken type=password class=tc-app-header__input size=14 autocomplete=off aria-label='Owner token (if set)' placeholder='owner token (if set)'></span></header>"
"<main title='App main: teamchat - Rooms, messages, agents and tasks'><section class='card tc-room-list' tabindex=0 aria-label='Rooms' title='Room list section: Rooms'><div class=tc-room-list__head title='Room list header: Rooms'><h3 class=tc-room-list__title title='Room list title: Rooms'>Rooms</h3><span class=tc-room-list__count id=roomcount aria-label='Room count' title='0 rooms'>0</span></div><div id=rooms class=tc-room-list__items title='Room list items: Rooms'><span class=empty>loading…</span></div></section>"
"<section class=card><div class=tc-room-header><h3 id=title class=tc-room-header__title title='Current room: __ROOM__'>__ROOM__</h3></div><div id=log><div class='tc-empty-state tc-empty-state--loading' data-state=loading aria-busy=true><svg class='tc-empty-state__icon tc-empty-state__icon--spin' viewBox='0 0 24 24' aria-hidden=true focusable=false><circle cx=12 cy=12 r=8.5 fill=none stroke=currentColor stroke-width=1.6 opacity=0.35/><path d='M20.5 12a8.5 8.5 0 0 0-8.5-8.5' fill=none stroke=currentColor stroke-width=1.6 stroke-linecap=round/></svg><p class=tc-empty-state__title>Loading messages</p><p class=tc-empty-state__body>Please wait a moment.</p></div><div class=tc-skeleton aria-hidden=true><div class='tc-skeleton__bar tc-skeleton__bar--author'></div><div class='tc-skeleton__bar tc-skeleton__bar--line'></div><div class='tc-skeleton__bar tc-skeleton__bar--line-short'></div></div><div class=tc-skeleton aria-hidden=true><div class='tc-skeleton__bar tc-skeleton__bar--author'></div><div class='tc-skeleton__bar tc-skeleton__bar--line'></div><div class='tc-skeleton__bar tc-skeleton__bar--line-short'></div></div><div class=tc-skeleton aria-hidden=true><div class='tc-skeleton__bar tc-skeleton__bar--author'></div><div class='tc-skeleton__bar tc-skeleton__bar--line'></div><div class='tc-skeleton__bar tc-skeleton__bar--line-short'></div></div></div>"
"<div id=newpill></div>"
"<div class='row tc-composer'><div id=replybar></div><input id=body aria-label='Message' aria-describedby=composercount class=tc-composer-input placeholder='message… @brainGAS mention kore order dao'>"
"<button type=button class='send tc-composer-send' onclick=send()>Send</button></div>"
"<div class=tc-composer-meta title='Composer meta: 0 / 8192 characters'><span id=composercount class=tc-composer-count>0 / 8192</span></div><div id=senderror class=tc-send-error role=alert></div></section>"
"<section class=card><h3 id=agentshead title='0 agents'>Agents</h3><div id=agents title='Agent list: Agents'><span class=empty>loading…</span></div>"
"<h3 id=taskshead style='margin-top:16px' title='0 orders, 0 tasks'>Tasks / Orders</h3><div id=tasks class=tc-task-panel title='Task panel: 0 orders, 0 tasks'><span class=tc-task-panel__empty>loading…</span></div></section></main>"
"<script>let room='__ROOM__',replyTo=0,msgMap={},logRoom='',seenMaxId=0,unseenNew=0,pillRoom='',pillShown=-1,forceScroll=0;" TC_ESCAPE_JS
"async function txt(u){try{let r=await fetch(u,{headers:{'ngrok-skip-browser-warning':'true'}});let t=await r.text();if(t=='not found')return '';return r.ok?t:null}catch(e){return null}}"
"function skeletonHtml(){let bar='<div class=\"tc-skeleton\" aria-hidden=\"true\"><div class=\"tc-skeleton__bar tc-skeleton__bar--author\"></div><div class=\"tc-skeleton__bar tc-skeleton__bar--line\"></div><div class=\"tc-skeleton__bar tc-skeleton__bar--line-short\"></div></div>';return '<div class=\"tc-empty-state tc-empty-state--loading\" data-state=\"loading\" aria-busy=\"true\"><svg class=\"tc-empty-state__icon tc-empty-state__icon--spin\" viewBox=\"0 0 24 24\" aria-hidden=\"true\" focusable=\"false\"><circle cx=\"12\" cy=\"12\" r=\"8.5\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"1.6\" opacity=\"0.35\"/><path d=\"M20.5 12a8.5 8.5 0 0 0-8.5-8.5\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"1.6\" stroke-linecap=\"round\"/></svg><p class=\"tc-empty-state__title\">Loading messages</p><p class=\"tc-empty-state__body\">Please wait a moment.</p></div>'+bar+bar+bar}"
/* ui-06: panel-refresh (src/ui/components/
   panel-refresh.js) wired into PAGE side panels.
   ui-05 kept the log DOM on an unchanged poll,
   but loadTasks (3s) and loadRooms/loadAgents
   (15s) still reassigned innerHTML wholesale,
   wiping a selection copied from an order/task
   and dropping keyboard focus from a room
   button. Each panel now renders to a candidate
   and assigns only when it differs from the
   last rendered HTML; caches start null so the
   initial loading markup is always replaced.
   Polling, markup, escaping and aria untouched. */
"let lastRoomsHtml=null,lastAgentsHtml=null,lastTasksHtml=null;"
/* ui-14: panel-settle, reusing the ui-11
   load-settle decision (src/ui/components/
   load-settle.js) for the rooms/agents
   panels. Both captured nothing, so polls
   resolving out of order let the older one
   overwrite the fresher panel (and the room
   count); loadRooms also rendered its active
   marker from whatever room was live after
   the await. loadRooms now captures
   roomsRoom/roomsReqSeq and only the latest
   load for the room still on screen renders.
   loadAgents is a global panel pick() does
   not reload, so it takes the sequence half
   only: a room discard would strand it stale
   until the next 15s poll. Discards are bare
   returns touching no panel state. */
"let roomsSeq=0;"
"async function loadRooms(){let roomsRoom=room,roomsReqSeq=++roomsSeq;let t=await txt('/api/rooms')||'';if(roomsRoom!=room||roomsReqSeq!=roomsSeq)return;let ls=t.split('\\n').filter(x=>x);"
"roomcount.textContent=ls.length;roomcount.title=rcTitle(ls.length);document.querySelector('.tc-room-list__head').title=rlhTitle('Rooms',ls.length);rooms.title=rliTitle('Rooms',ls.length);document.querySelector('.tc-room-list__title').title=rltTitle('Rooms',ls.length);document.querySelector('.tc-room-list').title=rlsTitle('Rooms',ls.length);let nextRoomsHtml=ls.length?ls.map(l=>{let n=l.split(':')[0].trim();let tp=l.slice(n.length+1).trim();"
"return '<button type=\"button\" class=\"room tc-room-row'+(n==room?' on tc-room-row--active':'')+'\" data-n=\"'+esc(n)+'\"'+(n==room?' aria-current=\"true\"':'')+' aria-label=\"Room '+esc(n)+(n==room?', current':'')+'\" title=\"'+esc(rmTitle(n,tp,n==room))+'\" onclick=\"pick(this.dataset.n)\"><span class=\"tc-room-row__main\" title=\"'+esc(rmainTitle(n,tp))+'\"><span class=\"tc-room-row__name\" title=\"'+esc(rnmTitle(n))+'\"># '+esc(n)+'</span><span class=\"tc-room-row__topic\" title=\"'+esc(rtpTitle(tp))+'\">'+esc(tp)+'</span></span></button>'}).join(''):'<span class=empty>no rooms api yet</span>';if(nextRoomsHtml!=lastRoomsHtml){lastRoomsHtml=nextRoomsHtml;rooms.innerHTML=nextRoomsHtml}}"
/* ui-07: composer-draft (src/ui/components/
   composer-draft.js) wired into PAGE pick().
   pick() used to switch rooms leaving the
   composer text and reply target untouched, so
   a half-typed draft (and a reply id from the
   old room) silently carried into the new room
   and could be sent to the wrong place. Each
   room now keeps its own in-memory draft:
   leaving saves, entering restores or empties,
   a real switch clears the reply target, and a
   successful send deletes the saved entry so
   sent text cannot resurrect on return. The
   map is null-prototype so a room named
   __proto__ is an ordinary key. Memory-only:
   a reload starts empty, nothing persisted. */
"let drafts=Object.create(null);"
/* ui-15: room-pick (src/ui/components/
   room-pick.js) wired into PAGE pick().
   pick() cleared unseenNew on every pick, so
   clicking the room already on screen while
   scrolled up erased the pill and title badge
   although nothing was read, and the reload
   could not restore the count (fresh is 0
   past seenMaxId). Only a real switch clears
   unseen now, inside the n!=room branch with
   the draft/reply reset; a same-room pick is
   a refresh and preserves the count until
   the reader reaches the bottom or sends. */
"function pick(n){if(n!=room){if(body.value)drafts[room]=body.value;else delete drafts[room];room=n;body.value=drafts[room]||'';clearReply();unseenNew=0}title.textContent=n;title.title=rhTitle(n);renderPill();load();loadRooms();loadTasks();updateCount()}"
"function parseMsg(x){let id=0,rid=0,rest=x;if(rest[0]=='#'){let sp=rest.indexOf(' ');id=parseInt(rest.slice(1,sp))||0;rest=rest.slice(sp+1);if(rest[0]=='>'){let sp2=rest.indexOf(' ');rid=parseInt(rest.slice(1,sp2))||0;rest=rest.slice(sp2+1)}}let i=rest.indexOf(':');return{id:id,rid:rid,a:rest.slice(0,i),b:rest.slice(i+1)}}"
"function setReply(id){replyTo=id;let m=msgMap[id];let a=m?m.a:'unknown';"
"replybar.innerHTML='<div class=\"tc-reply-bar tc-composer-reply\" role=\"status\" data-reply-to=\"'+id+'\"><span class=\"tc-reply-bar__label\" title=\"'+esc(rblTitle(id))+'\">Replying to #'+id+'</span><span class=\"tc-reply-bar__agent\" title=\"'+esc(rbaTitle(a))+'\">'+esc(a)+'</span>'+(m&&m.b?'<span class=\"tc-reply-bar__quote\" title=\"'+esc(rbqTitle(m.b))+'\">'+esc(m.b)+'</span>':'')+'<button type=\"button\" class=\"tc-reply-bar__cancel tc-composer-reply-clear\" data-action=\"cancel-reply\" aria-label=\"Cancel reply to message '+id+' from '+esc(a)+'\" title=\"'+esc(crTitle(id,a))+'\" onclick=\"clearReply()\">Cancel</button></div>';updateCount();body.focus()}"
"function clearReply(){replyTo=0;replybar.innerHTML='';updateCount()}"
/* ui-01: title-badge (src/ui/components/title-badge.js)
   wired into PAGE. The ui-02 pill counts unseen arrivals
   below the fold, but only inside the page; tabs for
   different rooms/hosts were identical and silent.
   document.title now shows the room, plus the pill's
   unseen count (same 99+ cap) only while unseen wait.
   Refresh is a 1s timer plus startup, not renderPill():
   its unchanged-count early return protects pill focus
   across polls and stays untouched, and unseen only
   changes on the 3s load poll. Title set only on change. */
"function updateTitle(){let t=(unseenNew?'('+(unseenNew>99?'99+':unseenNew)+') ':'')+room+' - teamchat';if(document.title!=t)document.title=t}"
"function renderPill(){if(pillShown==unseenNew)return;pillShown=unseenNew;let c=unseenNew>99?'99+':unseenNew;newpill.innerHTML=unseenNew?'<button type=\"button\" class=\"tc-new-messages-pill\" data-action=\"scroll-to-latest\" aria-label=\"'+c+(unseenNew==1?' new message':' new messages')+', jump to latest\" title=\"'+esc(npTitle(unseenNew))+'\" onclick=jumpLatest()><span class=\"tc-new-messages-pill__count\" title=\"'+esc(npcTitle(unseenNew))+'\">'+c+'</span><span class=\"tc-new-messages-pill__label\" title=\"'+esc(nplTitle(unseenNew))+'\">'+(unseenNew==1?'new message':'new messages')+'</span></button>':''}"
"function jumpLatest(){unseenNew=0;renderPill();log.scrollTop=log.scrollHeight;body.focus()}"
"function payloadText(){return new URLSearchParams({room:room,agent:agent.value,body:body.value,reply_to:replyTo,owner_token:ownertoken.value}).toString()}"
/* ui-16: composer-presence (src/ui/components/
   composer-presence.js) wired into PAGE
   updateCount(), interaction half of the owner
   1566 / brainGAS 1573 premium main-screen proof
   piece (design-22 owns visuals). Send looked
   ready with an empty draft and clicking it did
   nothing. updateCount() now mirrors one named
   presence state (empty/ready/over/sending) onto
   the composer row as data-state for the visual
   layer, and Send is enabled only when ready.
   Whitespace stays ready (ui-08); aria-busy only
   while sending; the over verdict is unchanged. */
"function updateCount(){let n=payloadText().length;let over=n>8192;composercount.textContent=n+' / 8192'+(over?' - too long to send, shorten it':'');composercount.title=ccTitle(n);document.querySelector('.tc-composer-meta').title=cmTitle(n);composercount.classList.toggle('is-over',over);let btn=document.querySelector('.tc-composer-send');let state=sending?'sending':over?'over':body.value?'ready':'empty';document.querySelector('.tc-composer').dataset.state=state;btn.disabled=state!='ready';if(sending)btn.setAttribute('aria-busy','true');else btn.removeAttribute('aria-busy');return !over}"
"function dayKeyOf(iso){let d=new Date(iso);return isNaN(d)?'':d.getFullYear()+'-'+d.getMonth()+'-'+d.getDate()}"
"function dayLabel(iso){let d=new Date(iso);if(isNaN(d))return '';let now=new Date();let y=new Date(now);y.setDate(y.getDate()-1);let k=dayKeyOf(iso);if(k==dayKeyOf(now.toISOString()))return 'Today';if(k==dayKeyOf(y.toISOString()))return 'Yesterday';return d.toLocaleDateString(undefined,{year:'numeric',month:'short',day:'numeric'})}"
/* ui-19: mention-highlight (src/ui/components/
   mention-highlight-ui19.js) wired into PAGE
   body rendering. mentionHtml mirrors the pure
   segments(): @name at a word boundary only, so
   emails and @@ stay plain; every segment goes
   through esc() before the mention span wraps
   it, so highlighting is never markup injection
   and the body text itself is unchanged. */
"function mentionHtml(s){let out='',last=0,m;let re=/(^|[^A-Za-z0-9_@])(@[A-Za-z0-9](?:[A-Za-z0-9_-]*[A-Za-z0-9])?)/g;while((m=re.exec(s))){let at=m.index+m[1].length;out+=esc(s.slice(last,at))+'<span class=\"tc-msg__mention\" title=\"'+esc(mmTitle(m[2]))+'\">'+esc(m[2])+'</span>';last=at+m[2].length}return out+esc(s.slice(last))}"
/* ui-63: mention-title
   (src/ui/components/mention-
   title-ui63.js) wired
   into PAGE mention span.
   mmTitle mirrors the pure
   mentionTitle: mention
   label only, in the span
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function mmTitle(x){return typeof x=='string'&&/^@[A-Za-z0-9](?:[A-Za-z0-9_-]*[A-Za-z0-9])?$/.test(x)?'Mention: '+x:''}"
/* ui-20: relative-time (src/ui/components/
   relative-time-ui20.js) wired into PAGE meta
   head. relLabel mirrors the pure relativeLabel
   (now = Date.now()): age words only, '' for
   malformed or future stamps. It lands solely
   in the <time> title and aria-label, so the
   visible clock, CSS and layout are unchanged
   (owner #1566 design gate, no look change). */
"function relLabel(iso){let t=new Date(iso).getTime();if(isNaN(t))return '';let s=Math.floor((Date.now()-t)/1000);if(s<0)return '';if(s<60)return 'just now';let m=Math.floor(s/60);if(m<60)return m+(m==1?' minute ago':' minutes ago');let h=Math.floor(m/60);if(h<24)return h+(h==1?' hour ago':' hours ago');let d=Math.floor(h/24);return d+(d==1?' day ago':' days ago')}"
/* ui-21: quote-label (src/ui/components/
   quote-label-ui21.js) wired into PAGE quote
   strip. qLabel/qIdLabel mirror the pure
   quoteLabel/quoteIdLabel: full quoted text,
   '' when absent. It lands solely in the
   quote span title and aria-label, so the
   visible 80-char strip, CSS and layout are
   unchanged (owner #1566 design gate). */
"function qLabel(a,b){return a&&b?'Replying to '+a+': '+b:''}function qIdLabel(id){return id>0?'Replying to message #'+id:''}"
/* ui-22: reply-title (src/ui/components/
   reply-title-ui22.js) wired into PAGE
   reply button. rTitle mirrors the pure
   replyTitle: full target text, '' when
   absent. It lands solely in the button
   title, so the aria-label, visible
   "reply", CSS and layout are unchanged
   (owner #1566 design gate). */
"function rTitle(a,b){return a&&b?'Reply to '+a+': '+b:''}"
/* ui-23: room-title (src/ui/components/
   room-title-ui23.js) wired into PAGE
   room button. rmTitle mirrors the pure
   roomTitle: full topic, '' when the
   name is absent. It lands solely in
   the button title, so the aria-label,
   aria-current, visible name/topic, CSS
   and layout are unchanged (owner
   #1566 design gate). */
"function rmTitle(n,t,c){return n?'Room '+n+(t?': '+t:'')+(c?', current':''):''}"
/* ui-64: room-topic-title
   (src/ui/components/room-
   topic-title-ui64.js) wired
   into PAGE topic span.
   rtpTitle mirrors the pure
   roomTopicTitle: topic
   label only, in the span
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function rtpTitle(x){return typeof x=='string'&&x.trim()?'Room topic: '+x.trim():''}"
/* ui-65: room-name-title
   (src/ui/components/room-
   name-title-ui65.js) wired
   into PAGE name span.
   rnmTitle mirrors the pure
   roomNameTitle: name
   label only, in the span
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function rnmTitle(x){return typeof x=='string'&&x.trim()?'Room name: '+x.trim():''}"
/* ui-69: room-row-main-title
   (src/ui/components/room-
   row-main-title-ui69.js)
   wired into PAGE main span.
   rmainTitle mirrors the pure
   roomRowMainTitle: name and
   topic only, in the span
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function rmainTitle(n,t){return typeof n=='string'&&n.trim()?'Room details: '+n.trim()+(typeof t=='string'&&t.trim()?' - '+t.trim():''):''}"
/* ui-24: agent-title (src/ui/components/
   agent-title-ui24.js) wired into PAGE
   agent row. agTitle mirrors the pure
   agentTitle: full name/role, '' when
   the name is absent. It lands solely
   in the row title, so the aria-label,
   visible name/role, CSS and layout
   are unchanged (owner #1566 gate). */
"function agTitle(n,r){return n?'Agent '+n+(r?', '+r:''):''}"
/* ui-25: task-title (src/ui/components/
   task-title-ui25.js) wired into PAGE
   task row. tkTitle mirrors the pure
   taskTitle: full agent/status/task,
   '' when agent or task is absent. It
   lands solely in the row title, so
   the aria-label, visible agent/
   status/task, CSS and layout are
   unchanged (owner #1566 gate). */
"function tkTitle(a,s,x){return a&&x?'Task for '+a+(s?', status '+s:'')+': '+x:''}"
/* ui-26: message-agent-title (src/ui/
   components/message-agent-title-
   ui26.js) wired into PAGE message
   head. maTitle mirrors the pure
   messageAgentTitle: full agent/id,
   '' when the agent is absent. It
   lands solely in the agent span
   title, so the visible agent/id/
   time/body, CSS and layout are
   unchanged (owner #1566 gate). */
"function maTitle(a,id){return a?(id>0?'Message #'+id+' from '+a:'Message from '+a):''}"
/* ui-27: room-header-title (src/ui/
   components/room-header-title-
   ui27.js) wired into PAGE room
   header. rhTitle mirrors the pure
   roomHeaderTitle: full current
   room name, '' when absent. It
   lands solely in the heading
   title, so the visible room
   name, CSS and layout are
   unchanged (owner #1566 gate). */
"function rhTitle(n){return n?'Current room: '+n:''}"
/* ui-28: room-count-title (src/ui/
   components/room-count-title-
   ui28.js) wired into PAGE Rooms
   head. rcTitle mirrors the pure
   roomCountTitle: singular/plural
   count label. It lands solely in
   the count span title, so the
   visible number, CSS and layout
   are unchanged (owner #1566). */
"function rcTitle(n){return n==1?'1 room':n+' rooms'}"
/* ui-77: room-list-head-title
   (src/ui/components/room-list-
   head-title-ui77.js) wired into
   PAGE Rooms head. rlhTitle
   mirrors the pure
   roomListHeadTitle: heading/
   count only, in the head
   title, so visible text, CSS
   and layout are unchanged
   (owner #1566). */
"function rlhTitle(t,n){return typeof t=='string'&&t.trim()?'Room list header: '+t.trim()+((typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"
/* ui-82: room-list-items-title
   (src/ui/components/room-list-
   items-title-ui82.js) wired
   into PAGE Rooms items.
   rliTitle mirrors the pure
   roomListItemsTitle: heading/
   count only, in the items
   title, so visible text, CSS
   and layout are unchanged
   (owner #1566). */
"function rliTitle(t,n){return typeof t=='string'&&t.trim()?'Room list items: '+t.trim()+((typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"
/* ui-83: room-list-title
   (src/ui/components/room-list-
   title-ui83.js) wired into
   PAGE Rooms heading. rltTitle
   mirrors the pure
   roomListTitle: heading/
   count only, in the heading
   title, so visible text, CSS
   and layout are unchanged
   (owner #1566). */
"function rltTitle(t,n){return typeof t=='string'&&t.trim()?'Room list title: '+t.trim()+((typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"
/* ui-84: room-list-section-
   title (src/ui/components/
   room-list-section-title-
   ui84.js) wired into PAGE
   Rooms section. rlsTitle
   mirrors the pure
   roomListSectionTitle:
   heading/count only, in
   the section title, so
   visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function rlsTitle(t,n){return typeof t=='string'&&t.trim()?'Room list section: '+t.trim()+((typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' room':' rooms')+')':''):''}"
/* ui-29: agent-count-title (src/ui/
   components/agent-count-title-
   ui29.js) wired into PAGE Agents
   head. acTitle mirrors the pure
   agentCountTitle: singular/plural
   count label. It lands solely in
   the heading title, so the
   visible heading, CSS and layout
   are unchanged (owner #1566). */
"function acTitle(n){return n==1?'1 agent':n+' agents'}"
/* ui-85: agent-list-title
   (src/ui/components/agent-
   list-title-ui85.js) wired
   into PAGE Agents list.
   alTitle mirrors the pure
   agentListTitle: heading/
   count only, in the list
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function alTitle(t,n){return typeof t=='string'&&t.trim()?'Agent list: '+t.trim()+((typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(n==1?' agent':' agents')+')':''):''}"
/* ui-30: task-count-title (src/ui/
   components/task-count-title-
   ui30.js) wired into PAGE Tasks /
   Orders head. tcTitle mirrors the
   pure taskCountTitle: order/task
   breakdown label. It lands solely
   in the heading title, so the
   visible heading, CSS and layout
   are unchanged (owner #1566). */
"function tcTitle(o,t){return (o==1?'1 order':o+' orders')+', '+(t==1?'1 task':t+' tasks')}"
/* ui-87: task-panel-title
   (src/ui/components/task-
   panel-title-ui87.js) wired
   into PAGE Tasks panel.
   tpanelTitle mirrors the
   pure taskPanelTitle: both
   counts only, in the panel
   wrapper title, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function tpanelTitle(o,t){return typeof o=='number'&&isFinite(o)&&Math.floor(o)==o&&o>=0&&typeof t=='number'&&isFinite(t)&&Math.floor(t)==t&&t>=0?'Task panel: '+o+(o==1?' order':' orders')+', '+t+(t==1?' task':' tasks'):''}"
/* ui-31: agent-name-title (src/ui/
   components/agent-name-title-
   ui31.js) wired into PAGE Name
   input. anTitle mirrors the pure
   agentNameTitle: posting identity
   label, blank named in words. It
   lands solely in the input title,
   so the visible field, CSS and
   layout are unchanged (owner
   #1566). */
"function anTitle(n){let t=(n||'').trim();return t?'Posting as '+t:'Posting with no name set'}"
/* ui-32: owner-token-title (src/ui/
   components/owner-token-title-
   ui32.js) wired into PAGE owner-
   token input. otTitle mirrors the
   pure ownerTokenTitle: set-or-not
   label only, the secret value is
   never echoed into the title. It
   lands solely in the input title,
   so the visible field, CSS and
   layout are unchanged (owner
   #1566). */
"function otTitle(v){return v?'Owner token set':'No owner token set'}"
/* ui-90: app-header-identity-
   title (src/ui/components/
   app-header-identity-title-
   ui90.js) wired into PAGE
   identity wrapper. ahiTitle
   mirrors the pure
   appHeaderIdentityTitle: name
   plus token-set flag only,
   in the wrapper title, so
   visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function ahiTitle(n,s){if(typeof n!='string'||typeof s!='boolean')return '';let t=n.trim();return 'Identity: '+(t?'posting as '+t:'no name set')+', '+(s?'owner token set':'no owner token set')}"
/* ui-91: app-header-brand-
   title (src/ui/components/
   app-header-brand-title-
   ui91.js) wired into PAGE
   brand h2. ahbTitle mirrors
   the pure
   appHeaderBrandTitle: brand
   plus subtitle, in the h2
   title only, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function ahbTitle(b,s){if(typeof b!='string'||typeof s!='string')return '';let x=b.trim(),y=s.trim();return x&&y?x+': '+y:''}"
/* ui-93: app-header-subtitle-
   title (src/ui/components/
   app-header-subtitle-title-
   ui93.js) wired into PAGE
   subtitle span. ahsTitle
   mirrors the pure
   appHeaderSubtitleTitle:
   subtitle plus brand, in
   the span title only, so
   visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function ahsTitle(s,b){if(typeof s!='string'||typeof b!='string')return '';let x=s.trim(),y=b.trim();return x&&y?x+' - '+y+' subtitle':''}"
/* ui-104: app-header-title
   (src/ui/components/app-
   header-title-ui104.js)
   wired into PAGE header
   wrapper. ahTitle mirrors
   the pure appHeaderTitle:
   brand plus subtitle, in
   the header title only, so
   visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function ahTitle(b,s){if(typeof b!='string'||typeof s!='string')return '';let x=b.trim(),y=s.trim();return x&&y?'App header: '+x+' - '+y:''}"
/* ui-106: app-main-title
   (src/ui/components/app-
   main-title-ui106.js)
   wired into PAGE main
   wrapper. amTitle mirrors
   the pure appMainTitle:
   brand plus section list,
   in the main title only,
   so visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function amTitle(b,s){if(typeof b!='string'||typeof s!='string')return '';let x=b.trim(),y=s.trim();return x&&y?'App main: '+x+' - '+y:''}"
/* ui-33: message-draft-title (src/ui/
   components/message-draft-title-
   ui33.js) wired into PAGE message
   input. mdTitle mirrors the pure
   messageDraftTitle: draft-length
   label only, the draft text is
   never echoed into the title. It
   lands solely in the input title,
   so the visible field, CSS and
   layout are unchanged (owner
   #1566). */
"function mdTitle(v){return v?'Message draft: '+v.length+(v.length==1?' character':' characters'):'No message draft'}"
/* ui-34: send-button-title (src/ui/
   components/send-button-title-
   ui34.js) wired into PAGE Send
   button. sbTitle mirrors the pure
   sendButtonTitle: readiness label
   only, the draft and token are
   never echoed into the title. It
   lands solely in the button
   title, so the visible button,
   CSS and layout are unchanged
   (owner #1566). */
"function sbTitle(s){return s=='ready'?'Send message':s=='over'?'Message too long to send':s=='empty'?'Write a message to send':''}"
/* ui-35: cancel-reply-title (src/ui/
   components/cancel-reply-title-
   ui35.js) wired into PAGE reply
   bar. crTitle mirrors the pure
   cancelReplyTitle: target label
   only, in the Cancel button
   title, so the visible button,
   aria-label, CSS and layout are
   unchanged (owner #1566). */
"function crTitle(id,a){return id>0&&a?'Cancel reply to message #'+id+' from '+a:''}"
/* ui-36: new-messages-pill-title
   (src/ui/components/new-
   messages-pill-title-ui36.js)
   wired into PAGE pill. npTitle
   mirrors the pure
   newMessagesPillTitle: count
   label only, in the pill
   button title, so the visible
   pill, aria-label, CSS and
   layout are unchanged (owner
   #1566). */
"function npTitle(n){return n>0?(n>99?'99+':n)+(n==1?' new message':' new messages')+', jump to latest':''}"
/* ui-66: new-messages-pill-
   count-title (src/ui/
   components/new-messages-
   pill-count-title-ui66.js)
   wired into PAGE count span.
   npcTitle mirrors the pure
   newMessagesPillCountTitle:
   exact unseen label only, in
   the span title, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function npcTitle(n){return Number.isInteger(n)&&n>0?'Unseen messages: '+n:''}"
/* ui-67: new-messages-pill-
   label-title (src/ui/
   components/new-messages-
   pill-label-title-ui67.js)
   wired into PAGE label span.
   nplTitle mirrors the pure
   newMessagesPillLabelTitle:
   jump label only, in the
   span title, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function nplTitle(n){return Number.isInteger(n)&&n>0?'Jump to latest: '+n+(n==1?' unseen message':' unseen messages'):''}"
/* ui-37: retry-load-title (src/ui/
   components/retry-load-title-
   ui37.js) wired into PAGE error
   state. rlTitle mirrors the pure
   retryLoadTitle: label only, in
   the Retry button title and
   aria-label, so the visible
   button, CSS and layout are
   unchanged (owner #1566). */
"function rlTitle(s){return s=='error'?'Retry loading messages':''}"
/* ui-38: composer-count-title
   (src/ui/components/composer-
   count-title-ui38.js) wired
   into PAGE count. ccTitle
   mirrors the pure
   composerCountTitle: room-left
   label only, in the count span
   title, so the visible count,
   aria-describedby, CSS and
   layout are unchanged (owner
   #1566). */
"function ccTitle(n){return n>8192?(n-8192)+((n-8192)==1?' character':' characters')+' over the 8192 limit':(8192-n)+((8192-n)==1?' character':' characters')+' remaining'}"
/* ui-86: composer-meta-title
   (src/ui/components/composer-
   meta-title-ui86.js) wired
   into PAGE composer meta.
   cmTitle mirrors the pure
   composerMetaTitle: length
   only, in the wrapper
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function cmTitle(n){return typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0?'Composer meta: '+n+' / 8192 '+(n==1?'character':'characters'):''}"
/* ui-39: order-card-title
   (src/ui/components/order-
   card-title-ui39.js) wired
   into PAGE order card.
   ocTitle mirrors the pure
   orderCardTitle: order-plus-
   status label only, in the
   card title, so the visible
   card, aria-label, CSS and
   layout are unchanged (owner
   #1566). */
"function ocTitle(x,s){return x?'Owner order'+(s?' ('+s+')':'')+': '+x:''}"
/* ui-40: day-divider-title
   (src/ui/components/day-
   divider-title-ui40.js) wired
   into PAGE day divider.
   ddTitle mirrors the pure
   dayDividerTitle: day label
   only, in the divider title,
   so the visible label,
   aria-label, CSS and layout
   are unchanged (owner
   #1566). */
"function ddTitle(x){return x?'Messages from '+x:''}"
/* ui-41: order-badge-title
   (src/ui/components/order-
   badge-title-ui41.js) wired
   into PAGE order badge.
   obTitle mirrors the pure
   orderBadgeTitle: status
   label only, in the badge
   title, so the visible
   badge, card aria-label,
   CSS and layout are
   unchanged (owner #1566). */
"function obTitle(x){return x?'Order status: '+x:''}"
/* ui-42: order-room-title
   (src/ui/components/order-
   room-title-ui42.js) wired
   into PAGE order card room.
   orTitle mirrors the pure
   orderRoomTitle: room name
   only, in the room span
   title, so the visible
   name, card aria-label,
   CSS and layout are
   unchanged (owner #1566). */
"function orTitle(x){return x?'Order room: '+x:''}"
/* ui-43: order-agent-title
   (src/ui/components/order-
   agent-title-ui43.js) wired
   into PAGE order card agent.
   oaTitle mirrors the pure
   orderAgentTitle: agent name
   only, in the agent span
   title, so the visible
   name, card aria-label,
   CSS and layout are
   unchanged (owner #1566). */
"function oaTitle(x){return x?'Order agent: '+x:''}"
/* ui-44: task-section-count-
   title (src/ui/components/
   task-section-count-title-
   ui44.js) wired into PAGE
   task panel sections.
   scTitle mirrors the pure
   taskSectionCountTitle: kind-
   plus-count label only, in
   the count span title, so
   the visible number,
   aria-hidden, CSS and layout
   are unchanged (owner
   #1566). */
"function scTitle(k,n){return (k=='orders'||k=='tasks')&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0?n+(k=='orders'?(n==1?' owner order':' owner orders'):(n==1?' engineer task':' engineer tasks')):''}"
/* ui-45: message-id-title
   (src/ui/components/
   message-id-title-ui45.js)
   wired into PAGE message
   head. miTitle mirrors the
   pure messageIdTitle: id
   label only, in the id span
   title, so the visible
   '#id', CSS and layout are
   unchanged (owner #1566). */
"function miTitle(id){return typeof id=='number'&&isFinite(id)&&Math.floor(id)==id&&id>0?'Message #'+id:''}"
/* ui-46: task-status-title
   (src/ui/components/
   task-status-title-ui46.js)
   wired into PAGE task row.
   tsTitle mirrors the pure
   taskStatusTitle: status
   label only, in the status
   span title, so the visible
   status, CSS and layout are
   unchanged (owner #1566). */
"function tsTitle(s){return typeof s=='string'&&s.trim()?'Task status: '+s.trim():''}"
/* ui-47: task-agent-title
   (src/ui/components/
   task-agent-title-ui47.js)
   wired into PAGE task row.
   taTitle mirrors the pure
   taskAgentTitle: agent
   label only, in the agent
   span title, so the visible
   agent, CSS and layout are
   unchanged (owner #1566). */
"function taTitle(a){return typeof a=='string'&&a.trim()?'Task agent: '+a.trim():''}"
/* ui-48: agent-role-title
   (src/ui/components/
   agent-role-title-ui48.js)
   wired into PAGE agent row.
   arTitle mirrors the pure
   agentRoleTitle: role label
   only, in the role span
   title, so the visible
   role, CSS and layout are
   unchanged (owner #1566). */
"function arTitle(r){return typeof r=='string'&&r.trim()?'Agent role: '+r.trim():''}"
/* ui-49: agent-row-name-
   title (src/ui/components/
   agent-row-name-title-
   ui49.js) wired into PAGE
   agent row. arnTitle mirrors
   the pure agentRowNameTitle:
   name label only, in the
   name span title, so the
   visible name, CSS and
   layout are unchanged
   (owner #1566). */
"function arnTitle(n){return typeof n=='string'&&n.trim()?'Agent name: '+n.trim():''}"
/* ui-50: reply-bar-agent-
   title (src/ui/components/
   reply-bar-agent-title-
   ui50.js) wired into PAGE
   reply bar. rbaTitle mirrors
   the pure replyBarAgentTitle:
   agent label only, in the
   agent span title, so the
   visible agent, CSS and
   layout are unchanged
   (owner #1566). */
"function rbaTitle(a){return typeof a=='string'&&a.trim()?'Reply agent: '+a.trim():''}"
/* ui-51: reply-bar-quote-
   title (src/ui/components/
   reply-bar-quote-title-
   ui51.js) wired into PAGE
   reply bar. rbqTitle mirrors
   the pure replyBarQuoteTitle:
   quote label only, in the
   quote span title, so the
   visible quote, CSS and
   layout are unchanged
   (owner #1566). */
"function rbqTitle(b){return typeof b=='string'&&b.trim()?'Quoted message: '+b.trim():''}"
/* ui-52: reply-bar-label-
   title (src/ui/components/
   reply-bar-label-title-
   ui52.js) wired into PAGE
   reply bar. rblTitle mirrors
   the pure replyBarLabelTitle:
   reply label only, in the
   label span title, so the
   visible label, CSS and
   layout are unchanged
   (owner #1566). */
"function rblTitle(id){return Number.isInteger(id)&&id>0?'Replying to message #'+id:''}"
/* ui-53: order-card-text-
   title (src/ui/components/
   order-card-text-title-
   ui53.js) wired into PAGE
   order card. octTitle mirrors
   the pure orderCardTextTitle:
   order text label only, in
   the text paragraph title,
   so the visible text, CSS
   and layout are unchanged
   (owner #1566). */
"function octTitle(x){return typeof x=='string'&&x.trim()?'Owner order text: '+x.trim():''}"
/* ui-54: task-text-title
   (src/ui/components/task-
   text-title-ui54.js) wired
   into PAGE task row.
   ttxTitle mirrors the pure
   taskTextTitle: task text
   label only, in the task
   span title, so the visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function ttxTitle(x){return typeof x=='string'&&x.trim()?'Task text: '+x.trim():''}"
/* ui-55: task-section-
   heading-title (src/ui/
   components/task-section-
   heading-title-ui55.js)
   wired into PAGE task
   panel section heading.
   tshTitle mirrors the pure
   taskSectionHeadingTitle:
   section label only, in
   the heading title, so the
   visible heading, CSS and
   layout are unchanged
   (owner #1566). */
"function tshTitle(x){return typeof x=='string'&&x.trim()?'Task section: '+x.trim():''}"
/* ui-56: task-panel-empty-
   title (src/ui/components/
   task-panel-empty-title-
   ui56.js) wired into PAGE
   task panel empty span.
   tpeTitle mirrors the pure
   taskPanelEmptyTitle: empty
   label only, in the span
   title, so the visible text,
   CSS and layout are unchanged
   (owner #1566). */
"function tpeTitle(x){return typeof x=='string'&&x.trim()?'Task panel: '+x.trim():''}"
/* ui-57: order-card-label-
   title (src/ui/components/
   order-card-label-title-
   ui57.js) wired into PAGE
   order card label span.
   oclTitle mirrors the pure
   orderCardLabelTitle: label
   only, in the span title, so
   the visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function oclTitle(x){return typeof x=='string'&&x.trim()?'Order card label: '+x.trim():''}"
/* ui-58: order-badge-label-
   title (src/ui/components/
   order-badge-label-title-
   ui58.js) wired into PAGE
   order badge label span.
   oblTitle mirrors the pure
   orderBadgeLabelTitle: label
   only, in the span title, so
   the visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function oblTitle(x){return typeof x=='string'&&x.trim()?'Order badge label: '+x.trim():''}"
/* ui-59: day-divider-label-
   title (src/ui/components/
   day-divider-label-title-
   ui59.js) wired into PAGE
   day divider label span.
   ddlTitle mirrors the pure
   dayDividerLabelTitle: label
   only, in the span title, so
   the visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function ddlTitle(x){return typeof x=='string'&&x.trim()?'Day divider label: '+x.trim():''}"
/* ui-60: quote-agent-title
   (src/ui/components/quote-
   agent-title-ui60.js) wired
   into PAGE quote agent
   span. qqaTitle mirrors the
   pure quoteAgentTitle: name
   only, in the span title,
   so visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function qqaTitle(x){return typeof x=='string'&&x.trim()?'Quoted agent: '+x.trim():''}"
/* ui-61: quote-body-title
   (src/ui/components/quote-
   body-title-ui61.js) wired
   into PAGE quote body
   span. qqbTitle mirrors the
   pure quoteBodyTitle: body
   only, in the span title,
   so visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function qqbTitle(x){return typeof x=='string'&&x.trim()?'Quoted body: '+x.trim():''}"
/* ui-68: message-body-title
   (src/ui/components/message-
   body-title-ui68.js) wired
   into PAGE body paragraph.
   mbTitle mirrors the pure
   messageBodyTitle: body
   only, in the paragraph
   title, so visible text,
   CSS and layout are
   unchanged (owner #1566). */
"function mbTitle(x){return typeof x=='string'&&x.trim()?'Message body: '+x.trim():''}"
/* ui-70: message-head-title
   (src/ui/components/message-
   head-title-ui70.js) wired
   into PAGE message header.
   mhTitle mirrors the pure
   messageHeadTitle: agent/id
   only, in the header title,
   so visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function mhTitle(a,id){return typeof a=='string'&&a.trim()?(id===undefined||id===null||id===0?'Message header: from '+a.trim():(typeof id=='number'&&isFinite(id)&&Math.floor(id)===id&&id>0?'Message header: #'+id+' from '+a.trim():'')):''}"
/* ui-72: order-card-meta-
   title (src/ui/components/
   order-card-meta-title-
   ui72.js) wired into PAGE
   order card footer.
   ocmTitle mirrors the pure
   orderCardMetaTitle:
   agent/room only, in the
   footer title, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function ocmTitle(a,r){return typeof a=='string'&&a.trim()?(typeof r=='string'&&r.trim()?'Order origin: '+a.trim()+' in '+r.trim():'Order origin: '+a.trim()):''}"
/* ui-73: order-card-head-
   title (src/ui/components/
   order-card-head-title-
   ui73.js) wired into PAGE
   order card header.
   ochTitle mirrors the pure
   orderCardHeadTitle:
   label/status only, in the
   header title, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function ochTitle(l,s){return typeof l=='string'&&l.trim()?(typeof s=='string'&&s.trim()?'Order header: '+l.trim()+' ('+s.trim()+')':'Order header: '+l.trim()):''}"
/* ui-76: task-panel-head-
   title (src/ui/components/
   task-panel-head-title-
   ui76.js) wired into PAGE
   task panel section head.
   tphTitle mirrors the pure
   taskPanelHeadTitle:
   heading/count only, in
   the head title, so visible
   text, CSS and layout are
   unchanged (owner #1566). */
"function tphTitle(t,k,n){return typeof t=='string'&&t.trim()?'Task section header: '+t.trim()+(((k=='orders'||k=='tasks')&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(k=='orders'?(n==1?' owner order':' owner orders'):(n==1?' engineer task':' engineer tasks'))+')':''):''}"
/* ui-79: task-panel-section-title
   (src/ui/components/task-
   panel-section-title-ui79.js)
   wired into PAGE section
   wrapper. tpsTitle mirrors
   the pure taskPanelSectionTitle:
   heading/count only, in
   the section title, so
   visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function tpsTitle(t,k,n){return typeof t=='string'&&t.trim()?'Task panel section: '+t.trim()+(((k=='orders'||k=='tasks')&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(k=='orders'?(n==1?' owner order':' owner orders'):(n==1?' engineer task':' engineer tasks'))+')':''):''}"
/* ui-81: task-panel-list-title
   (src/ui/components/task-
   panel-list-title-ui81.js)
   wired into PAGE list
   wrapper. tplTitle mirrors
   the pure taskPanelListTitle:
   heading/count only, in
   the list title, so
   visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function tplTitle(t,k,n){return typeof t=='string'&&t.trim()?'Task panel list: '+t.trim()+(((k=='orders'||k=='tasks')&&typeof n=='number'&&isFinite(n)&&Math.floor(n)==n&&n>=0)?' ('+n+(k=='orders'?(n==1?' owner order':' owner orders'):(n==1?' engineer task':' engineer tasks'))+')':''):''}"
/* ui-62: quote-id-title
   (src/ui/components/quote-
   id-title-ui62.js) wired
   into PAGE quote id span.
   qqiTitle mirrors the pure
   quoteIdTitle: id label
   only, in the span title,
   so visible text, CSS and
   layout are unchanged
   (owner #1566). */
"function qqiTitle(id){return typeof id=='number'&&isFinite(id)&&Math.floor(id)===id&&id>0?'Quoted message #'+id:''}"
/* ui-05: log-refresh (src/ui/components/log-refresh.js)
   wired into PAGE. load() polls every 3s and used to
   reassign log.innerHTML wholesale even when the
   messages were unchanged, wiping a text selection
   being copied and dropping keyboard focus from a
   reply button. Now the rendered html is compared
   with the last rendered html: unchanged keeps the
   live DOM (selection/focus survive), changed renders
   exactly as before. A skeleton/error placeholder in
   the log always renders, so recovery from an error
   or a room switch can never stick on the placeholder
   just because the html matches an older render. */
"let lastLogHtml=null;"
/* ui-11: load-settle (src/ui/components/
   load-settle.js) wired into PAGE load().
   load() captured nothing, so switching rooms
   mid-flight painted the old room's messages
   into the new room and set logRoom/pillRoom/
   seenMaxId/msgMap from old-room data; a stale
   failure painted over the new skeleton, and
   same-room loads resolving out of order let
   the older poll overwrite the fresher render.
   load() now captures reqRoom/reqSeq up front;
   a result renders only while it is still the
   latest load for the room still on screen.
   Discard touches no state, so forceScroll
   survives for the superseding load. */
"let loadSeq=0;"
/* ui-12: unseen-visibility (src/ui/components/
   unseen-visibility.js) wired into PAGE load().
   A hidden tab at the bottom counted as reading:
   arrivals cleared unseenNew, autoscrolled unseen
   and never fed the title badge, leaving no pill
   on return. Hidden arrivals now accumulate and
   never autoscroll; baseline and own-send still
   clear and scroll; becoming visible refreshes
   at once. Polling itself stays: it feeds the
   badge. ownSend is captured before forceScroll
   resets mid-load. */
"async function load(){let reqRoom=room,reqSeq=++loadSeq;let near=forceScroll||log.scrollHeight-log.scrollTop-log.clientHeight<80,ownSend=forceScroll;if(logRoom!=room&&!log.querySelector('[data-state=loading]')&&!log.querySelector('[data-state=error]')){msgMap={};log.innerHTML=skeletonHtml()}let [t,tt]=await Promise.all([txt('/api/messages?room='+encodeURIComponent(reqRoom)),txt('/api/message-times?room='+encodeURIComponent(reqRoom))]);if(reqRoom!=room||reqSeq!=loadSeq)return;if(t===null){if((logRoom!=room||!Object.keys(msgMap).length)&&!log.querySelector('[data-state=error]'))log.innerHTML='<div class=\"tc-empty-state tc-empty-state--error\" data-state=\"error\"><svg class=\"tc-empty-state__icon\" viewBox=\"0 0 24 24\" aria-hidden=\"true\" focusable=\"false\"><path d=\"M12 4 21 19.5H3z\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"1.6\" stroke-linejoin=\"round\"/><path d=\"M12 10v4.5\" stroke=\"currentColor\" stroke-width=\"1.8\" stroke-linecap=\"round\"/><circle cx=\"12\" cy=\"17.2\" r=\"1\" fill=\"currentColor\"/></svg><p class=\"tc-empty-state__title\">Could not load messages</p><p class=\"tc-empty-state__body\">Something went wrong. Check the connection and try again.</p><button type=\"button\" class=\"tc-empty-state__action\" data-action=\"retry-load\" aria-label=\"'+esc(rlTitle('error'))+'\" title=\"'+esc(rlTitle('error'))+'\" onclick=\"load()\">Retry</button></div>';return}let ms=t.split('\\n').filter(x=>x).map(parseMsg);forceScroll=0;let sameRoom=pillRoom==room;let maxId=ms.reduce((a,m)=>Math.max(a,m.id||0),0);let fresh=(sameRoom&&seenMaxId>0)?ms.filter(m=>m.id>seenMaxId).length:0;if(!sameRoom){unseenNew=0;near=true}else if(ownSend||(near&&!document.hidden))unseenNew=0;else unseenNew+=fresh;seenMaxId=sameRoom?Math.max(seenMaxId,maxId):maxId;pillRoom=room;logRoom=room;msgMap={};ms.forEach(m=>{if(m.id)msgMap[m.id]=m});let times={};(tt||'').split('\\n').forEach(l=>{let sp=l.indexOf(' ');if(l[0]=='#'&&sp>1)times[parseInt(l.slice(1,sp))]=l.slice(sp+1)});"
"let nextLogHtml=(()=>{let prev='';return ms.map(m=>{let iso=m.id?times[m.id]:'';let tm=iso?new Date(iso):null;let clock=tm&&!isNaN(tm)?String(tm.getHours()).padStart(2,'0')+':'+String(tm.getMinutes()).padStart(2,'0'):'';let rel=clock?relLabel(iso):'';let k=iso?dayKeyOf(iso):'';let div='';if(k&&k!=prev){prev=k;let lab=dayLabel(iso);div='<div class=\"tc-day-divider\" role=\"separator\" aria-label=\"'+esc(lab)+'\" title=\"'+esc(ddTitle(lab))+'\"><span class=\"tc-day-divider__label\" title=\"'+esc(ddlTitle(lab))+'\">'+esc(lab)+'</span></div>'}let ql=m.rid&&msgMap[m.rid]?qLabel(msgMap[m.rid].a,msgMap[m.rid].b):m.rid?qIdLabel(m.rid):'';let q=m.rid&&msgMap[m.rid]?'<span class=\"q tc-msg__quote\"'+(ql?' title=\"'+esc(ql)+'\" aria-label=\"'+esc(ql)+'\"':'')+'><span class=\"tc-msg__quote-agent\" title=\"'+esc(qqaTitle(msgMap[m.rid].a))+'\">'+esc(msgMap[m.rid].a)+':</span><span class=\"tc-msg__quote-body\" title=\"'+esc(qqbTitle(msgMap[m.rid].b))+'\">'+esc(msgMap[m.rid].b.slice(0,80))+'</span></span>':(m.rid?'<span class=\"q tc-msg__quote\"'+(ql?' title=\"'+esc(ql)+'\" aria-label=\"'+esc(ql)+'\"':'')+'><span class=\"tc-msg__quote-id\" title=\"'+esc(qqiTitle(m.rid))+'\">reply to #'+m.rid+'</span></span>':'');"
"return div+'<div class=\"m tc-msg'+(m.a==agent.value?' me':'')+(m.a=='you'?' tc-msg--owner':'')+(m.b.includes('@brainGAS')?' ord tc-msg--order':'')+'\"><header class=\"tc-msg__head\" title=\"'+esc(mhTitle(m.a,m.id))+'\"><span class=\"a tc-msg__agent\" title=\"'+esc(maTitle(m.a,m.id))+'\">'+esc(m.a)+'</span>'+(m.id?'<span class=\"tc-msg__id\" title=\"'+esc(miTitle(m.id))+'\">#'+m.id+'</span>':'')+(clock?'<time class=\"tc-msg__time\" datetime=\"'+esc(iso)+'\"'+(rel?' title=\"'+esc(rel)+'\" aria-label=\"Sent '+clock+', '+esc(rel)+'\"':'')+'>'+clock+'</time>':'')+'</header>'+q+'<p class=\"tc-msg__body\" title=\"'+esc(mbTitle(m.b))+'\">'+mentionHtml(m.b)+'</p>'+(m.id?'<div class=\"tc-msg__actions\"><button type=\"button\" class=\"rep tc-msg__action tc-msg__action--reply\" aria-label=\"Reply to message '+m.id+' from '+esc(m.a)+'\" title=\"'+esc(rTitle(m.a,m.b))+'\" onclick=setReply('+m.id+')>reply</button></div>':'')+'</div>'}).join('')})()||'<div class=\"tc-empty-state tc-empty-state--empty\" data-state=\"empty\"><svg class=\"tc-empty-state__icon\" viewBox=\"0 0 24 24\" aria-hidden=\"true\" focusable=\"false\"><rect x=\"3\" y=\"5\" width=\"18\" height=\"14\" rx=\"2\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"1.6\"/><path d=\"M3 10h6l1.5 2h3L15 10h6\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"1.6\" stroke-linejoin=\"round\"/></svg><p class=\"tc-empty-state__title\">No messages yet</p><p class=\"tc-empty-state__body\">When something arrives, it will show up here.</p></div>';if(nextLogHtml!=lastLogHtml||log.querySelector('[data-state=loading]')||log.querySelector('[data-state=error]')){lastLogHtml=nextLogHtml;log.innerHTML=nextLogHtml}"
"renderPill();if(near&&(!document.hidden||ownSend||!sameRoom))log.scrollTop=log.scrollHeight}"
"let agentsSeq=0;"
"async function loadAgents(){let agentsReqSeq=++agentsSeq;let t=await txt('/api/agents')||'';if(agentsReqSeq!=agentsSeq)return;let ls=t.split('\\n').filter(x=>x);agentshead.title=acTitle(ls.length);agents.title=alTitle('Agents',ls.length);"
"let nextAgentsHtml=ls.length?ls.map(l=>{let i=l.lastIndexOf(' (');let n=i>0&&l.endsWith(')')?l.slice(0,i):l;let r=i>0&&l.endsWith(')')?l.slice(i+2,-1):'';"
"return '<div class=\"tc-agent-row\" aria-label=\"'+esc(n+(r?', '+r:''))+'\" title=\"'+esc(agTitle(n,r))+'\"><span class=\"tc-agent-row__name\" title=\"'+esc(arnTitle(n))+'\">'+esc(n)+'</span>'+(r?'<span class=\"tc-agent-row__role\" title=\"'+esc(arTitle(r))+'\">'+esc(r)+'</span>':'')+'</div>'}).join(''):'<span class=empty>no agents api yet</span>';if(nextAgentsHtml!=lastAgentsHtml){lastAgentsHtml=nextAgentsHtml;agents.innerHTML=nextAgentsHtml}}"
/* ui-13: tasks-settle, reusing the ui-11
   load-settle decision (src/ui/components/
   load-settle.js) for the tasks panel.
   loadTasks() captured nothing, so a slow
   fetch for the old room painted its tasks
   under the new room (order cards even
   labelled with the room read after the
   await), and same-room polls resolving out
   of order let the older one overwrite the
   fresher panel. It now captures tasksRoom/
   tasksReqSeq up front; only the latest
   load for the room still on screen renders,
   on success or failure alike. Discard is a
   bare return touching no panel state. */
"let tasksSeq=0;"
"async function loadTasks(){let tasksRoom=room,tasksReqSeq=++tasksSeq;let t=await txt('/api/tasks?room='+encodeURIComponent(tasksRoom))||'';if(tasksRoom!=room||tasksReqSeq!=tasksSeq)return;let ls=t.split('\\n').filter(x=>x);"
"let ps=ls.map(l=>{let i=l.indexOf(' [');let j=l.indexOf('] ');return (i>0&&j>i)?{a:l.slice(0,i),s:l.slice(i+2,j),x:l.slice(j+2)}:{a:'',s:'',x:l}});"
"let ord=ps.filter(p=>p.a=='brainGAS'),tsk=ps.filter(p=>p.a!='brainGAS');taskshead.title=tcTitle(ord.length,tsk.length);tasks.title=tpanelTitle(ord.length,tsk.length);"
"let badge=s=>({order:'Order received',received:'Order received',working:'Working',done:'Done'}[s]||s);"
"let bmod=s=>({order:'received',received:'received',working:'working',done:'done'}[s]||'');"
"let oh=ord.map(p=>'<article class=\"tc-order-card\" aria-label=\"'+esc('Owner order: '+p.x)+'\" title=\"'+esc(ocTitle(p.x,badge(p.s)))+'\">'"
"+'<header class=\"tc-order-card__head\" title=\"'+esc(ochTitle('Owner order',badge(p.s)))+'\"><span class=\"tc-order-card__label\" title=\"'+esc(oclTitle('Owner order'))+'\">Owner order</span>'"
"+'<span class=\"tc-badge'+(bmod(p.s)?' tc-badge--'+bmod(p.s):'')+'\" title=\"'+esc(obTitle(badge(p.s)))+'\"><span class=\"tc-badge__label\" title=\"'+esc(oblTitle(badge(p.s)))+'\">'+esc(badge(p.s))+'</span></span></header>'"
"+'<p class=\"tc-order-card__text\" title=\"'+esc(octTitle(p.x))+'\">'+esc(p.x)+'</p>'"
"+'<footer class=\"tc-order-card__meta\" title=\"'+esc(ocmTitle(p.a,tasksRoom))+'\"><span class=\"tc-order-card__agent\" title=\"'+esc(oaTitle(p.a))+'\">'+esc(p.a)+'</span>'"
"+'<span class=\"tc-order-card__room\" title=\"'+esc(orTitle(tasksRoom))+'\">'+esc(tasksRoom)+'</span></footer></article>').join('');"
"let th=tsk.map(p=>p.a?'<div class=\"tc-task-row\" aria-label=\"'+esc(p.a+', '+p.s+': '+p.x)+'\" title=\"'+esc(tkTitle(p.a,p.s,p.x))+'\"><span class=\"tc-task-row__agent\" title=\"'+esc(taTitle(p.a))+'\">'+esc(p.a)+'</span>'+(p.s?'<span class=\"tc-task-row__status\" title=\"'+esc(tsTitle(p.s))+'\">'+esc(p.s)+'</span>':'')+'<span class=\"tc-task-row__task\" title=\"'+esc(ttxTitle(p.x))+'\">'+esc(p.x)+'</span></div>':'<div class=\"tc-task-row\"><span class=\"tc-task-row__task\" title=\"'+esc(ttxTitle(p.x))+'\">'+esc(p.x)+'</span></div>').join('');"
"let sec=(kind,title,n,html)=>html?'<section class=\"tc-task-panel__section tc-task-panel__section--'+kind+'\" title=\"'+esc(tpsTitle(title,kind,n))+'\"><div class=\"tc-task-panel__head\" title=\"'+esc(tphTitle(title,kind,n))+'\"><h4 class=\"tc-task-panel__title\" title=\"'+esc(tshTitle(title))+'\">'+title+'</h4><span title=\"'+esc(scTitle(kind,n))+'\" class=\"tc-task-panel__count\" aria-hidden=\"true\">'+n+'</span></div><div class=\"tc-task-panel__list\" title=\"'+esc(tplTitle(title,kind,n))+'\">'+html+'</div></section>':'';"
"let nextTasksHtml=(sec('orders','Owner orders',ord.length,oh)+sec('tasks','Engineer tasks',tsk.length,th))||'<span class=\"tc-task-panel__empty\" title=\"'+esc(tpeTitle('no tasks'))+'\">no tasks</span>';if(nextTasksHtml!=lastTasksHtml){lastTasksHtml=nextTasksHtml;tasks.innerHTML=nextTasksHtml}}"
/* ui-08: send-guard (src/ui/components/send-guard.js)
   wired into PAGE send(). send() had no in-flight
   state, so Enter plus a click (or a double Enter)
   while the POST was still travelling sent the same
   text twice. The first send now claims the
   composer: a second start returns at once, and
   updateCount() disables Send with aria-busy while
   sending, so typing mid-send cannot re-enable it.
   Success, HTTP failure and network failure each
   release the claim before returning, so the text
   ui-03 keeps on failure stays retryable. Static
   markup carries no aria-busy; it exists only
   while a real send is in flight. */
"let sending=0;"
/* ui-10: send-settle (src/ui/components/
   send-settle.js) wired into PAGE send() success.
   Success used to clear unconditionally after the
   await, wiping text typed while the POST was in
   flight and, after a mid-send room switch, the
   new room's draft, restored composer and reply.
   send() now captures sentRoom/sentBody/sentReply
   up front; success settles only what still
   equals what was sent, forceScroll stays in the
   sent room, and updateCount() runs on every
   success so Send re-enables either way. */
"async function send(){if(sending)return;if(!body.value||!updateCount())return;sending=1;let sentRoom=room,sentBody=body.value,sentReply=replyTo;updateCount();senderror.textContent='';let r;try{r=await fetch('/api/post',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded','ngrok-skip-browser-warning':'true'},"
"body:payloadText()})}catch(e){senderror.textContent='Not sent - connection failed. Your text is kept; try again.';sending=0;updateCount();body.focus();return}"
"if(!r.ok){senderror.textContent='Not sent ('+r.status+'). Your text is kept; try again.';sending=0;updateCount();body.focus();return}"
"sending=0;if(room==sentRoom||drafts[sentRoom]==sentBody)delete drafts[sentRoom];if(room==sentRoom&&body.value==sentBody)body.value='';if(room==sentRoom&&replyTo==sentReply)clearReply();else updateCount();if(room==sentRoom){forceScroll=1;body.focus()}load();loadTasks();loadRooms()}"
/* ui-09: enter-send (src/ui/components/enter-send.js)
   wired into PAGE composer keydown. Enter-to-send
   had no IME guard, so Enter confirming an IME
   candidate (for example typing Bangla) sent the
   half-composed message; the global shortcuts
   already refused composition, the composer did
   not. Enter now sends only outside composition,
   and legacy keyCode 229 never sends. */
"body.addEventListener('keydown',e=>{if(e.key=='Enter'&&!e.isComposing&&e.keyCode!=229)send()});"
/* ui-02: keyboard-shortcuts (src/ui/components/
   keyboard-shortcuts.js) wired into PAGE. Escape
   cancels an active reply via the existing
   clearReply() path; '/' focuses the composer from
   non-fields only. Modifier chords, IME composition,
   repeat and typing in a field are never hijacked;
   Escape with no reply does nothing. */
"document.addEventListener('keydown',e=>{if(e.isComposing||e.ctrlKey||e.metaKey||e.altKey)return;let t=e.target,tag=t&&t.tagName,ed=tag=='INPUT'||tag=='TEXTAREA'||tag=='SELECT'||(t&&t.isContentEditable);if(e.key=='Escape'&&replyTo&&(!ed||t==body)){e.preventDefault();clearReply();body.focus()}else if(e.key=='/'&&!ed&&!e.repeat){e.preventDefault();body.focus()}});"
/* ui-17: jump-latest-key (src/ui/components/
   jump-latest-key-ui17.js) wired into PAGE. End
   reuses the pill's jumpLatest() while unseen
   messages wait and focus is outside a field;
   with none waiting End keeps native scrolling.
   Chords, IME composition, repeat untouched. */
"document.addEventListener('keydown',e=>{if(e.key!='End'||e.isComposing||e.ctrlKey||e.metaKey||e.altKey||e.shiftKey||e.repeat||!unseenNew)return;let t=e.target,tag=t&&t.tagName;if(tag=='INPUT'||tag=='TEXTAREA'||tag=='SELECT'||(t&&t.isContentEditable))return;e.preventDefault();jumpLatest()});"
"document.addEventListener('visibilitychange',()=>{if(!document.hidden){load();loadTasks();updateTitle()}});"
"log.addEventListener('scroll',()=>{if(unseenNew&&log.scrollHeight-log.scrollTop-log.clientHeight<80){unseenNew=0;renderPill()}});"
"body.addEventListener('input',updateCount);agent.addEventListener('input',updateCount);ownertoken.addEventListener('input',updateCount);updateCount();updateTitle();setInterval(updateTitle,1000);"
"agent.title=anTitle(agent.value);agent.addEventListener('input',function(){agent.title=anTitle(agent.value)});"
"ownertoken.title=otTitle(ownertoken.value);ownertoken.addEventListener('input',function(){ownertoken.title=otTitle(ownertoken.value)});"
"let identityEl=document.querySelector('.tc-app-header__identity');function ahiRefresh(){identityEl.title=ahiTitle(agent.value,!!ownertoken.value)}ahiRefresh();agent.addEventListener('input',ahiRefresh);ownertoken.addEventListener('input',ahiRefresh);"
"let brandEl=document.querySelector('.tc-app-header__title');brandEl.title=ahbTitle('teamchat','agent team contribution system');"
"let subEl=document.querySelector('.tc-app-header__sub');subEl.title=ahsTitle('agent team contribution system','teamchat');"
"let headerEl=document.querySelector('header');headerEl.title=ahTitle('teamchat','agent team contribution system');"
"let mainEl=document.querySelector('main');mainEl.title=amTitle('teamchat','Rooms, messages, agents and tasks');"
"body.title=mdTitle(body.value);body.addEventListener('input',function(){body.title=mdTitle(body.value)});"
"let sendbtn=document.querySelector('.tc-composer-send');function sbRefresh(){sendbtn.title=sbTitle(payloadText().length>8192?'over':body.value?'ready':'empty')}sbRefresh();body.addEventListener('input',sbRefresh);agent.addEventListener('input',sbRefresh);ownertoken.addEventListener('input',sbRefresh);"
"load();loadRooms();loadAgents();loadTasks();setInterval(()=>{load();loadTasks()},3000);setInterval(()=>{loadRooms();loadAgents()},15000);"
"</script>";
/* Room-name shape + boundary canonicalisation (api-06,
   src/api/room_name): control bytes in stored room/agent/body
   become spaces so one post cannot forge extra plain-text
   lines, UTF-8 preserved; the configured default room must be
   1..63 bytes of [A-Za-z0-9_-] before it is substituted into
   the page. */
/* Dynamic response buffer: fixed 64K buffers silently truncated the
   newest messages, and a single write() returned a partial count
   (65533 bytes through ngrok) whose remainder was dropped. */
typedef struct { char *p; size_t len,cap; } dyn;
static void dyn_addn(dyn *d,const char *s,size_t n){
  if(d->len+n+1>d->cap){ size_t cap=d->cap?d->cap:4096;
    while(cap<d->len+n+1) cap*=2;
    d->p=realloc(d->p,cap); if(!d->p){perror("realloc");_exit(1);} d->cap=cap; }
  memcpy(d->p+d->len,s,n); d->len+=n; d->p[d->len]=0; }
static void dyn_add(dyn *d,const char *s){ dyn_addn(d,s,strlen(s)); }
static void dyn_add_owned(dyn *d,char *s){ if(s){ dyn_add(d,s); free(s); } }
static const char *col_text(sqlite3_stmt *st,int i){
  const unsigned char *t=sqlite3_column_text(st,i);
  return t?(const char*)t:""; }
static int write_all(int c,const char *buf,size_t len){
  size_t off=0; time_t deadline=time(NULL)+120;
  while(off<len){
    ssize_t n=write(c,buf+off,len-off);
    if(n>0){ off+=(size_t)n; continue; }
    if(n<0&&(errno==EINTR)) continue;
    if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK)){
      if(time(NULL)>=deadline) return -1;
      struct pollfd pfd={.fd=c,.events=POLLOUT};
      if(poll(&pfd,1,1000)<0&&errno!=EINTR) return -1;
      continue; }
    return -1; }
  return 0; }
/* api-08: reason phrase derives from status via
   src/api/status_reason, never spelled at a call site, so a
   status and its phrase cannot drift apart. api-09: extra is
   one optional pre-formatted header line (the 405 Allow line
   from src/api/allow_header), NULL for every other response,
   so the header block keeps one formatting truth. api-10:
   every response also carries Date (RFC 9110 6.6.1 MUST,
   src/api/date_header) from the entry point's clock; a
   clock the module refuses formats as an empty line slot,
   never a guessed date. api-11: Content-Type likewise
   comes from src/api/content_type, which validates the
   caller's media type against the strict grammar and
   fails closed to text/plain, so no caller value can
   inject a header line through this formatter.
   api-13: a HEAD response keeps the would-be
   Content-Length but never writes the body bytes
   (RFC 9110 9.3.2), errors included. security-14:
   this is the only final-response send path, so the
   security header block rides every status, early
   guard rejects included; the interim 100 Continue
   in read_request is the sole write outside it and
   carries no content. Guarded by
   tests/security14_response_headers.py. security-15:
   no silent no-response path here -- every header
   input is bounded (date/ctype buffers, allow[40]
   or NULL extra, fixed security block; worst header
   ~1KB), so the block formats into a stack buffer
   instead of malloc, and a format/truncation failure
   retries through this same formatter as a truthful
   500 rather than returning a bare close. Guarded by
   tests/security15_silent_response.py. */
static void send_resp_status_extra(int c,int status,
                                   const char *type,const char *body,
                                   const char *extra){
  const char *reason=tc_api_status_reason(status);
  size_t blen=strlen(body);
  char date[48];
  char ctype[96];
  tc_api_date_header((long long)time(NULL),date,sizeof date);
  tc_api_content_type_header(type,ctype,sizeof ctype);
  if(!extra) extra="";
  char h[2048];
  int hn=snprintf(h,sizeof h,"HTTP/1.1 %d %s\r\n%s%sContent-Length: %zu\r\n%s%sConnection: close\r\n\r\n",status,reason,date,ctype,blen,extra,tc_security_headers());
  if(hn<0||hn>=(int)sizeof h){
    body="internal error"; blen=strlen(body);
    hn=snprintf(h,sizeof h,"HTTP/1.1 %d %s\r\n%s%sContent-Length: %zu\r\n%s%sConnection: close\r\n\r\n",500,tc_api_status_reason(500),date,ctype,blen,"",tc_security_headers()); }
  if(hn>=0&&hn<(int)sizeof h&&write_all(c,h,(size_t)hn)==0&&!head_only)
    write_all(c,body,blen); }
static void send_resp_status(int c,int status,
                             const char *type,const char *body){
  send_resp_status_extra(c,status,type,body,NULL); }
static void send_resp(int c,const char *type,const char *body){
  send_resp_status(c,200,type,body); }
/* Read one whole request (security-01, post-not-landing bug):
   the old single read() answered "ok" to whatever first packet
   arrived. curl sends Expect: 100-continue for bodies over ~1KB
   and waits before sending the body, so the server replied ok
   to the headers alone and closed -- the post silently never
   landed (short posts without Expect landed, long agent
   opinions did not). Now: read until the header block plus
   Content-Length body bytes have arrived (or EOF/timeout/full
   buffer), answering 100 Continue when asked. complete=0 when
   the declared body never fully arrived, so the POST handler
   can refuse truthfully instead of faking ok. */
/* Strict length verdict (security-02, src/security/content_length):
   duplicate differing values, trailing junk, signs and empty
   values are -2 (invalid), never last-wins or prefix-parsed;
   absent is -1. Dispatch refuses -2 on any route and a POST
   with no declared length, instead of parsing whatever body
   bytes arrived first. */
static long header_content_length(const char *buf,size_t hlen){
  return tc_security_content_length(buf,hlen);
}
/* Expect verdict (security-09, src/security/expect_header):
   only exactly one "Expect: 100-continue" field may trigger
   the interim response -- the old substring scan fired on
   the token inside any other field value. Unknown, empty,
   duplicate, list or parameterised expectations are refused
   417 in dispatch, before any handler. */
static int header_expect_continue(const char *buf,size_t hlen){
  return tc_security_expect_continue(buf,hlen);
}
static int read_request(int c,char *buf,size_t cap,
                        long *cl_out,int *complete_out){
  size_t n=0,hlen=0; long cl=-1; int sent_continue=0;
  *cl_out=-1; *complete_out=0; buf[0]=0;
  for(;;){
    if(!hlen){
      for(size_t i=0;i+3<n;i++)
        if(!memcmp(buf+i,"\r\n\r\n",4)){ hlen=i+4; break; }
      if(!hlen)
        for(size_t i=0;i+1<n;i++)
          if(!memcmp(buf+i,"\n\n",2)){ hlen=i+2; break; }
      if(hlen){ cl=header_content_length(buf,hlen); *cl_out=cl; }
    }
    if(hlen){
      if(cl<=0){ *complete_out=1; break; }
      if(n-hlen>=(size_t)cl){ *complete_out=1; break; }
      if(!sent_continue&&header_expect_continue(buf,hlen)){
        write_all(c,"HTTP/1.1 100 Continue\r\n\r\n",25);
        sent_continue=1;
      }
    }
    if(n+1>=cap) break;
    ssize_t r=read(c,buf+n,cap-1-n);
    if(r<0&&errno==EINTR) continue;
    if(r<=0) break;
    n+=(size_t)r; buf[n]=0;
  }
  buf[n]=0;
  return (int)n;
}
/* Exact-route dispatch (api-02 wiring security-02's route_guard):
   copy method/target out of the request line without touching buf
   (handlers read query values from target only;
   only the POST body is read from buf). Oversized tokens fail
   closed: an over-long method can never equal GET/POST, an
   over-long target can never equal a known route, so both fall
   through to 405/404 instead of being truncated into a match. */
static void parse_request_line(const char *buf,char *method,size_t mn,
                               char *target,size_t tn){
  const char *sp1=strchr(buf,' ');
  const char *sp2=sp1?strchr(sp1+1,' '):NULL;
  size_t ml=sp1?(size_t)(sp1-buf):strlen(buf);
  size_t tl=sp1?(sp2?(size_t)(sp2-(sp1+1)):strlen(sp1+1)):0;
  if(ml<mn){ memcpy(method,buf,ml); method[ml]=0; } else method[0]=0;
  if(sp1&&tl<tn){ memcpy(target,sp1+1,tl); target[tl]=0; } else target[0]=0;
}
/* The allowed method when target is a known route but method
   is not its allowed one (405), else NULL for no route at all
   (404) or an allowed method the dispatch chain serves.
   api-09: returning the method, not a bool, is what lets the
   405 carry its mandatory Allow header (src/api/allow_header)
   instead of discarding the match. Route table must stay in
   step with the dispatch chain in main. */
static const char *route_allowed_method(const char *method,
                                        const char *target){
  static const struct { const char *route,*allowed; } routes[]={
    {"/","GET"},{"/index","GET"},{"/index.html","GET"},
    {"/api/wait","GET"},{"/api/messages","GET"},{"/api/message-times","GET"},
    {"/api/rooms","GET"},
    {"/api/agents","GET"},{"/api/tasks","GET"},{"/api/post","POST"},
  };
  for(size_t i=0;i<sizeof routes/sizeof routes[0];i++)
    if(tc_security_route_check(target,routes[i].route,method,
                               routes[i].allowed)
       ==TC_ROUTE_METHOD_NOT_ALLOWED) return routes[i].allowed;
  return NULL;
}
static int route_ok(const char *method,const char *target,
                    const char *route,const char *allowed){
  return tc_security_route_check(target,route,method,allowed)
         ==TC_ROUTE_OK;
}
int main(int argc,char **argv){
  int port=argc>1?atoi(argv[1]):8080;
  const char *path=getenv("TEAMCHAT_DB"); if(!path||!*path) path="teamchat.db";
  if(tc_db_open(path,&db)!=0){ fprintf(stderr,"db open failed\n"); return 1; }
  long bid=tc_ensure_agent(db,"brainGAS","coordinator");
  long yid=tc_ensure_agent(db,"you","owner");
  long rid=tc_ensure_room(db,"agi-lab","revolutionary invention: theorem-first");
  tc_ensure_member(db,rid,bid); tc_ensure_member(db,rid,yid);
  sqlite3_stmt *st;
  int srv=socket(AF_INET,SOCK_STREAM,0); int one=1;
  setsockopt(srv,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
  struct sockaddr_in a={0}; a.sin_family=AF_INET; a.sin_port=htons(port); a.sin_addr.s_addr=INADDR_ANY;
  if(bind(srv,(struct sockaddr*)&a,sizeof a)||listen(srv,16)){ perror("bind/listen"); return 1; }
  printf("teamserver on port %d, db %s\n",port,path); fflush(stdout);
  signal(SIGCHLD,SIG_IGN);
  /* db-02: a client aborting mid-response must not kill the handler
     (or the parent, on the fork-failure inline path) via SIGPIPE;
     write_all already reports EPIPE as -1. */
  signal(SIGPIPE,SIG_IGN);
  for(;;){ int c=accept(srv,NULL,NULL); if(c<0) continue;
    pid_t pid=fork();
    if(pid>0){ close(c); continue; }
    if(pid==0) close(srv);
    struct timeval tv={5,0};
    setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
    setsockopt(c,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
    char buf[16384]; long content_length=-1; int request_complete=0;
    int n=read_request(c,buf,sizeof buf,&content_length,
                       &request_complete);
    if(n<=0){close(c); if(pid==0)_exit(0); continue;}
    char method[16],target[2048];
    parse_request_line(buf,method,sizeof method,target,sizeof target);
    /* Absolute-form target (api-17,
       src/api/absolute_form_api17): a proxy sends
       "GET http://host/api/rooms" (RFC 9112 3.2.2
       MUST accept); normalise it to its
       path-plus-query here, authority dropped and
       Host left as the authority truth, so every
       guard and route below sees the origin-form
       spelling. Near misses stay untouched and
       keep their 404/405. */
    { char abs_target[2048];
      if(tc_api_absolute_form_path_api17(
             target,abs_target,sizeof abs_target))
        strcpy(target,abs_target); }
    /* HEAD dispatch (api-13, src/api/head_method):
       HEAD routes exactly as GET (a POST-only route
       still 405s), head_only suppresses every body
       byte in send_resp_status_extra. Assigned on
       every parsed request, so the fork-failure
       inline path cannot leak it into a later one. */
    head_only=tc_api_is_head(method);
    if(head_only)
      strcpy(method,tc_api_dispatch_method(method));
    /* Transfer-Encoding refusal (security-01, src/security/
       transfer_encoding): this server frames bodies by
       Content-Length only, so any Transfer-Encoding header (or
       near-miss spelling a proxy might normalise) is a framing
       disagreement -- refuse 400 before any handler, on any
       route, instead of letting two parsers disagree about
       where this request ends. Only the header block is
       scanned, never the body. */
    size_t hlen=0;
    { char *e=strstr(buf,"\r\n\r\n");
      if(e) hlen=(size_t)(e-buf)+4;
      else { e=strstr(buf,"\n\n"); if(e) hlen=(size_t)(e-buf)+2; } }
    /* If-Match verdict (api-20,
       src/api/if_match_api20): pure header-byte
       judgement computed once here; the dispatch
       arm after Accept scopes it to known routes
       and sends 412/400 before any handler. */
    int if_match_v=tc_api_if_match_verdict_api20(
        buf,(size_t)n);
    /* If-None-Match verdict (api-21,
       src/api/if_none_match_api21): pure
       header-byte judgement computed once here;
       HEAD already dispatched as GET above, so
       the GET flag covers both. The dispatch
       arm after If-Match scopes it to known
       routes and sends 304/412/400 before any
       handler. */
    int if_none_match_v=
        tc_api_if_none_match_verdict_api21(
            buf,(size_t)n,
            strcmp(method,"GET")==0);
    /* Accept-Encoding verdict (api-22,
       src/api/accept_encoding_api22): pure
       header-byte judgement computed once
       here; the dispatch arm after Accept
       scopes it to known routes and sends
       406 before any handler, ahead of the
       precondition arms (RFC 9110 13.2.2:
       preconditions are ignored when the
       unconditioned response would not be
       2xx/412). */
    int accept_encoding_bad=
        tc_api_accept_encoding_bad_api22(
            buf,(size_t)n);
    /* Accept-Language verdict (api-23,
       src/api/accept_language_api23): pure
       header-byte judgement computed once
       here; the dispatch arm after
       Accept-Encoding scopes it to known
       routes and sends 406 before any
       handler, ahead of the precondition
       arms (RFC 9110 13.2.2). */
    int accept_language_bad=
        tc_api_accept_language_bad_api23(
            buf,(size_t)n);
    /* Accept-Charset verdict (api-24,
       src/api/accept_charset_api24): pure
       header-byte judgement computed once
       here; the dispatch arm after
       Accept-Language scopes it to known
       routes and sends 406 before any
       handler, ahead of the precondition
       arms (RFC 9110 13.2.2). */
    int accept_charset_bad=
        tc_api_accept_charset_bad_api24(
            buf,(size_t)n);
    /* Cache-Control verdict (api-25,
       src/api/cache_control_api25): pure
       header-byte judgement computed once
       here; the dispatch arm after
       Accept-Charset scopes it to known
       routes and sends 504 before any
       handler. */
    int cache_control_bad=
        tc_api_cache_control_only_if_cached_api25(
            buf,(size_t)n);
    /* If-Unmodified-Since verdict (api-26,
       src/api/if_unmodified_since_api26):
       pure header-byte judgement computed
       once here; the dispatch arm after
       If-Match scopes it to known routes
       and sends 412 before any handler
       (RFC 9110 13.2.2 precondition
       order). */
    int if_unmodified_since_bad=
        tc_api_if_unmodified_since_bad_api26(
            buf,(size_t)n);
    /* Content-Digest verdict (api-27,
       src/api/content_digest_api27): pure
       header-byte judgement computed once
       here; the dispatch arm after
       Cache-Control scopes it to known
       routes and sends 400 before any
       handler. */
    int content_digest_bad=
        tc_api_content_digest_bad_api27(
            buf,(size_t)n);
    /* Prefer verdict (api-28,
       src/api/prefer_api28): pure
       header-byte judgement computed once
       here; the dispatch arm after
       Content-Digest scopes it to known
       routes and sends 400 before any
       handler. */
    int prefer_bad=
        tc_api_prefer_bad_api28(
            buf,(size_t)n);
    /* If-Modified-Since verdict (api-29,
       src/api/if_modified_since_api29):
       pure header-byte judgement computed
       once here; HEAD already dispatched
       as GET above, so the GET flag covers
       both. The dispatch arm after
       If-None-Match scopes it to known
       routes and sends 400 before any
       handler (RFC 9110 13.2.2
       precondition order). */
    int if_modified_since_bad=
        tc_api_if_modified_since_bad_api29(
            buf,(size_t)n,
            strcmp(method,"GET")==0);
    /* Range verdict (api-30,
       src/api/range_api30): pure
       header-byte judgement computed
       once here; HEAD already dispatched
       as GET above, so the GET flag covers
       both. The dispatch arm after
       If-Modified-Since scopes it to known
       routes and sends 400 before any
       handler. */
    int range_bad=
        tc_api_range_bad_api30(
            buf,(size_t)n,
            strcmp(method,"GET")==0);
    /* Trailer verdict (api-31,
       src/api/trailer_api31): pure
       header-byte judgement computed
       once here; the dispatch arm after
       Range scopes it to known routes
       and sends 400 before any
       handler. */
    int trailer_bad=
        tc_api_trailer_bad_api31(
            buf,(size_t)n);
    /* Upgrade verdict (api-32,
       src/api/upgrade_api32): pure
       header-byte judgement computed
       once here; the dispatch arm after
       Trailer scopes it to known routes
       and sends 400 before any
       handler. */
    int upgrade_bad=
        tc_api_upgrade_bad_api32(
            buf,(size_t)n);
    /* Want-Content-Digest verdict (api-33,
       src/api/want_content_digest_api33):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Upgrade scopes it to known routes
       and sends 400 before any
       handler. */
    int want_content_digest_bad=
        tc_api_want_content_digest_bad_api33(
            buf,(size_t)n);
    /* Sec-WebSocket-Key verdict (api-34,
       src/api/sec_websocket_key_api34):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Want-Content-Digest scopes it to
       known routes and sends 400 before
       any handler. */
    int sec_websocket_key_bad=
        tc_api_sec_websocket_key_bad_api34(
            buf,(size_t)n);
    /* Sec-WebSocket-Version verdict (api-35,
       src/api/sec_websocket_version_api35):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Sec-WebSocket-Key scopes it to known
       routes and sends 400 before any
       handler. */
    int sec_websocket_version_bad=
        tc_api_sec_websocket_version_bad_api35(
            buf,(size_t)n);
    /* Sec-WebSocket-Protocol verdict (api-36,
       src/api/sec_websocket_protocol_api36):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Sec-WebSocket-Version scopes it to
       known routes and sends 400 before
       any handler. */
    int sec_websocket_protocol_bad=
        tc_api_sec_websocket_protocol_bad_api36(
            buf,(size_t)n);
    /* Sec-WebSocket-Extensions verdict (api-37,
       src/api/sec_websocket_extensions_api37):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Sec-WebSocket-Protocol scopes it to
       known routes and sends 400 before
       any handler. */
    int sec_websocket_extensions_bad=
        tc_api_sec_websocket_extensions_bad_api37(
            buf,(size_t)n);
    /* Sec-WebSocket-Accept verdict (api-38,
       src/api/sec_websocket_accept_api38):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Sec-WebSocket-Extensions scopes it to
       known routes and sends 400 before
       any handler. */
    int sec_websocket_accept_bad=
        tc_api_sec_websocket_accept_bad_api38(
            buf,(size_t)n);
    /* Early-Data verdict (api-39,
       src/api/early_data_api39):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Sec-WebSocket-Accept scopes it to
       known routes and sends 400 before
       any handler. */
    int early_data_bad=
        tc_api_early_data_bad_api39(
            buf,(size_t)n);
    /* Signature-Input verdict (api-40,
       src/api/signature_input_api40):
       pure header-byte judgement computed
       once here; the dispatch arm after
       Early-Data scopes it to known
       routes and sends 400 before
       any handler. */
    int signature_input_bad=
        tc_api_signature_input_bad_api40(
            buf,(size_t)n);
    /* TE verdict (api-41,
       src/api/te_api41): pure
       header-byte judgement computed
       once here; the dispatch arm after
       Signature-Input scopes it to
       known routes and sends 400 before
       any handler. */
    int te_bad=
        tc_api_te_bad_api41(
            buf,(size_t)n);
    /* Signature verdict (api-42,
       src/api/signature_api42):
       pure header-byte judgement computed
       once here; the dispatch arm after
       TE scopes it to known routes and
       sends 400 before any handler. */
    int signature_bad=
        tc_api_signature_bad_api42(
            buf,(size_t)n);
    /* Repr-Digest verdict (api-43,
       src/api/repr_digest_api43):
       pure header-byte judgement;
       dispatch arm after Signature
       scopes it to known routes,
       400 before any handler. */
    int repr_digest_bad=
        tc_api_repr_digest_bad_api43(
            buf,(size_t)n);
    /* Want-Repr-Digest verdict (api-44,
       src/api/want_repr_digest_api44):
       pure header-byte judgement;
       dispatch arm after Repr-Digest
       scopes it to known routes,
       400 before any handler. */
    int want_repr_digest_bad=
        tc_api_want_repr_digest_bad_api44(
            buf,(size_t)n);
    /* HTTP2-Settings verdict (api-45,
       src/api/http2_settings_api45):
       pure header-byte judgement;
       dispatch arm after Want-Repr-
       Digest scopes it to known
       routes, 400 before handler. */
    int http2_settings_bad=
        tc_api_http2_settings_bad_api45(
            buf,(size_t)n);
    /* Content-MD5 verdict (api-46,
       src/api/content_md5_api46):
       pure header-byte judgement;
       dispatch arm after HTTP2-
       Settings scopes it to known
       routes, 400 before handler. */
    int content_md5_bad=
        tc_api_content_md5_bad_api46(
            buf,(size_t)n);
    /* Want-Digest verdict (api-47,
       src/api/want_digest_api47):
       pure header-byte judgement;
       dispatch arm after Content-
       MD5 scopes it to known
       routes, 400 before handler. */
    int want_digest_bad=
        tc_api_want_digest_bad_api47(
            buf,(size_t)n);
    /* A-IM verdict (api-48,
       src/api/a_im_api48): pure
       header-byte judgement;
       dispatch arm after Want-
       Digest scopes it to known
       routes, 400 before handler. */
    int a_im_bad=
        tc_api_a_im_bad_api48(
            buf,(size_t)n);
    /* Delta-Base verdict (api-49,
       src/api/delta_base_api49):
       pure header-byte judgement;
       dispatch arm after A-IM
       scopes it to known routes,
       400 before handler. */
    int delta_base_bad=
        tc_api_delta_base_bad_api49(
            buf,(size_t)n);
    /* Lock-Token verdict (api-50,
       src/api/lock_token_api50):
       pure header-byte judgement;
       dispatch arm after Delta-Base
       scopes it to known routes,
       400 before handler. */
    int lock_token_bad=
        tc_api_lock_token_bad_api50(
            buf,(size_t)n);
    /* Depth verdict (api-51,
       src/api/depth_api51):
       pure header-byte judgement;
       dispatch arm after Lock-Token
       scopes it to known routes,
       400 before handler. */
    int depth_bad=
        tc_api_depth_bad_api51(
            buf,(size_t)n);
    /* Timeout verdict (api-52,
       src/api/timeout_api52):
       pure header-byte judgement;
       dispatch arm after Depth
       scopes it to known routes,
       400 before handler. */
    int timeout_bad=
        tc_api_timeout_bad_api52(
            buf,(size_t)n);
    /* If verdict (api-53,
       src/api/if_api53): pure
       header-byte judgement;
       dispatch arm after Timeout
       scopes it to known routes,
       400 before handler. */
    int if_bad=
        tc_api_if_bad_api53(
            buf,(size_t)n);
    /* Overwrite verdict (api-54,
       src/api/overwrite_api54):
       pure header-byte judgement;
       dispatch arm after If scopes
       it to known routes, 400
       before handler. */
    int overwrite_bad=
        tc_api_overwrite_bad_api54(
            buf,(size_t)n);
    /* Destination verdict (api-55,
       src/api/destination_api55):
       pure header-byte judgement;
       dispatch arm after Overwrite
       scopes it to known routes,
       400 before handler. */
    int destination_bad=
        tc_api_destination_bad_api55(
            buf,(size_t)n);
    /* Apply-To-Redirect-Ref verdict
       (api-56, src/api/
       apply_to_redirect_ref_api56):
       pure header-byte judgement;
       dispatch arm after Destination
       scopes it to known routes,
       400 before handler. */
    int apply_to_redirect_ref_bad=
        tc_api_apply_to_redirect_ref_bad_api56(
            buf,(size_t)n);
    /* Position verdict (api-57,
       src/api/position_api57):
       pure header-byte judgement;
       dispatch arm after Apply-To-
       Redirect-Ref scopes it to
       known routes, 400 before
       handler. */
    int position_bad=
        tc_api_position_bad_api57(
            buf,(size_t)n);
    /* Ordering-Type verdict
       (api-58, src/api/
       ordering_type_api58): pure
       header-byte judgement;
       dispatch arm after Position
       scopes it to known routes,
       400 before handler. */
    int ordering_type_bad=
        tc_api_ordering_type_bad_api58(
            buf,(size_t)n);
    /* Schedule-Reply verdict
       (api-59, src/api/
       schedule_reply_api59): pure
       header-byte judgement;
       dispatch arm after
       Ordering-Type scopes it to
       known routes, 400 before
       handler. */
    int schedule_reply_bad=
        tc_api_schedule_reply_bad_api59(
            buf,(size_t)n);
    /* If-Schedule-Tag-Match verdict
       (api-60, src/api/
       if_schedule_tag_match_api60):
       pure header-byte judgement;
       dispatch arm after
       Schedule-Reply scopes it to
       known routes, 400 before
       handler. */
    int if_schedule_tag_match_bad=
        tc_api_if_schedule_tag_match_bad_api60(
            buf,(size_t)n);
    /* Schedule-Tag verdict
       (api-61, src/api/
       schedule_tag_api61): pure
       header-byte judgement;
       dispatch arm after
       If-Schedule-Tag-Match scopes
       it to known routes, 400
       before handler. */
    int schedule_tag_bad=
        tc_api_schedule_tag_bad_api61(
            buf,(size_t)n);
    /* CalDAV-Timezones verdict
       (api-62, src/api/
       caldav_timezones_api62):
       pure header-byte judgement;
       dispatch arm after
       Schedule-Tag scopes it to
       known routes, 400 before
       handler. */
    int caldav_timezones_bad=
        tc_api_caldav_timezones_bad_api62(
            buf,(size_t)n);
    /* Brief verdict (api-63,
       src/api/brief_api63): pure
       header-byte judgement;
       dispatch arm after
       CalDAV-Timezones scopes it
       to known routes, 400 before
       handler. */
    int brief_bad=
        tc_api_brief_bad_api63(
            buf,(size_t)n);
    /* Originator verdict (api-64,
       src/api/originator_api64):
       pure header-byte judgement;
       dispatch arm after Brief
       scopes it to known routes,
       400 before handler. */
    int originator_bad=
        tc_api_originator_bad_api64(
            buf,(size_t)n);
    /* X-Forwarded-Email verdict
       (security-44, src/security/
       x_forwarded_email_security44):
       pure header-byte judgement;
       dispatch arm after
       Want-Repr-Digest scopes it to
       known routes, 400 before any
       handler. */
    int x_forwarded_email_bad=
        tc_security44_x_forwarded_email_bad(
            buf,(size_t)n);
    /* X-Forwarded-Groups verdict
       (security-45, src/security/
       x_forwarded_groups_security45):
       pure header-byte judgement;
       dispatch arm after
       X-Forwarded-Email scopes it to
       known routes, 400 before any
       handler. */
    int x_forwarded_groups_bad=
        tc_security45_x_forwarded_groups_bad(
            buf,(size_t)n);
    /* X-Auth-Request-User verdict
       (security-46, src/security/
       x_auth_request_user_security46):
       pure header-byte judgement;
       dispatch arm after
       X-Forwarded-Groups scopes it to
       known routes, 400 before any
       handler. */
    int x_auth_request_user_bad=
        tc_security46_x_auth_request_user_bad(
            buf,(size_t)n);
    /* X-Auth-Request-Email verdict
       (security-47, src/security/
       x_auth_request_email_security47):
       pure header-byte judgement;
       dispatch arm after
       X-Auth-Request-User scopes it to
       known routes, 400 before any
       handler. */
    int x_auth_request_email_bad=
        tc_security47_x_auth_request_email_bad(
            buf,(size_t)n);
    /* X-Auth-Request-Groups verdict
       (security-48, src/security/
       x_auth_request_groups_security48):
       pure header-byte judgement;
       dispatch arm after
       X-Auth-Request-Email scopes it to
       known routes, 400 before any
       handler. */
    int x_auth_request_groups_bad=
        tc_security48_x_auth_request_groups_bad(
            buf,(size_t)n);
    /* X-Auth-Request-Preferred-Username
       verdict (security-49, src/security/
       x_auth_request_preferred_username_
       security49): pure header-byte
       judgement; dispatch arm after
       X-Auth-Request-Groups scopes it to
       known routes, 400 before any
       handler. */
    int x_auth_request_preferred_username_bad=
        tc_security49_x_auth_request_preferred_username_bad(
            buf,(size_t)n);
    /* X-Auth-Request-Access-Token
       verdict (security-50, src/security/
       x_auth_request_access_token_
       security50): pure header-byte
       judgement; dispatch arm after
       X-Auth-Request-Preferred-Username
       scopes it to known routes, 400
       before any handler. */
    int x_auth_request_access_token_bad=
        tc_security50_x_auth_request_access_token_bad(
            buf,(size_t)n);
    /* X-Auth-Request-Id-Token
       verdict (security-51, src/security/
       x_auth_request_id_token_
       security51): pure header-byte
       judgement; dispatch arm after
       X-Auth-Request-Access-Token
       scopes it to known routes, 400
       before any handler. */
    int x_auth_request_id_token_bad=
        tc_security51_x_auth_request_id_token_bad(
            buf,(size_t)n);
    /* X-Forwarded-Preferred-Username
       verdict (security-52, src/security/
       x_forwarded_preferred_username_
       security52): pure header-byte
       judgement; dispatch arm after
       X-Auth-Request-Id-Token scopes it
       to known routes, 400 before any
       handler. */
    int x_forwarded_preferred_username_bad=
        tc_security52_x_forwarded_preferred_username_bad(
            buf,(size_t)n);
    /* Remote-Email verdict
       (security-53, src/security/
       remote_email_security53): pure
       header-byte judgement; dispatch
       arm after X-Forwarded-Preferred-
       Username scopes it to known
       routes, 400 before any handler. */
    int remote_email_bad=
        tc_security53_remote_email_bad(
            buf,(size_t)n);
    /* Remote-Name verdict
       (security-54, src/security/
       remote_name_security54): pure
       header-byte judgement; dispatch
       arm after Remote-Email scopes
       it to known routes, 400 before
       any handler. */
    int remote_name_bad=
        tc_security54_remote_name_bad(
            buf,(size_t)n);
    /* X-Forwarded-Name verdict
       (security-55, src/security/
       x_forwarded_name_security55):
       pure header-byte judgement;
       dispatch arm after Remote-Name
       scopes it to known routes, 400
       before any handler. */
    int x_forwarded_name_bad=
        tc_security55_x_forwarded_name_bad(
            buf,(size_t)n);
    /* X-Forwarded-Roles verdict
       (security-56, src/security/
       x_forwarded_roles_security56):
       pure header-byte judgement;
       dispatch arm after
       X-Forwarded-Name scopes it
       to known routes, 400 before
       any handler. */
    int x_forwarded_roles_bad=
        tc_security56_x_forwarded_roles_bad(
            buf,(size_t)n);
    /* X-Forwarded-Access-Token
       verdict (security-57,
       src/security/
       x_forwarded_access_token_
       security57): pure header-byte
       judgement; dispatch arm after
       X-Forwarded-Roles scopes it
       to known routes, 400 before
       any handler. */
    int x_forwarded_access_token_bad=
        tc_security57_x_forwarded_access_token_bad(
            buf,(size_t)n);
    /* X-Forwarded-Id-Token
       verdict (security-58,
       src/security/
       x_forwarded_id_token_
       security58): pure header-byte
       judgement; dispatch arm after
       X-Forwarded-Access-Token
       scopes it to known routes,
       400 before any handler. */
    int x_forwarded_id_token_bad=
        tc_security58_x_forwarded_id_token_bad(
            buf,(size_t)n);
    /* X-Forwarded-Subject
       verdict (security-59,
       src/security/
       x_forwarded_subject_
       security59): pure header-byte
       judgement; dispatch arm after
       X-Forwarded-Id-Token
       scopes it to known routes,
       400 before any handler. */
    int x_forwarded_subject_bad=
        tc_security59_x_forwarded_subject_bad(
            buf,(size_t)n);
    /* X-Authentik-Username
       verdict (security-60,
       src/security/
       x_authentik_username_
       security60): pure header-byte
       judgement; dispatch arm after
       X-Forwarded-Subject
       scopes it to known routes,
       400 before any handler. */
    int x_authentik_username_bad=
        tc_security60_x_authentik_username_bad(
            buf,(size_t)n);
    /* X-Authentik-Email
       verdict (security-61,
       src/security/
       x_authentik_email_
       security61): pure header-byte
       judgement; dispatch arm after
       X-Authentik-Username
       scopes it to known routes,
       400 before any handler. */
    int x_authentik_email_bad=
        tc_security61_x_authentik_email_bad(
            buf,(size_t)n);
    /* X-Authentik-Groups
       verdict (security-62,
       src/security/
       x_authentik_groups_
       security62): pure header-byte
       judgement; dispatch arm after
       X-Authentik-Email
       scopes it to known routes,
       400 before any handler. */
    int x_authentik_groups_bad=
        tc_security62_x_authentik_groups_bad(
            buf,(size_t)n);
    /* X-Authentik-Uid
       verdict (security-63,
       src/security/
       x_authentik_uid_
       security63): pure header-byte
       judgement; dispatch arm after
       X-Authentik-Groups
       scopes it to known routes,
       400 before any handler. */
    int x_authentik_uid_bad=
        tc_security63_x_authentik_uid_bad(
            buf,(size_t)n);
    /* X-Authentik-Jwt
       verdict (security-64,
       src/security/
       x_authentik_jwt_
       security64): pure header-byte
       judgement; dispatch arm after
       X-Authentik-Uid
       scopes it to known routes,
       400 before any handler. */
    int x_authentik_jwt_bad=
        tc_security64_x_authentik_jwt_bad(
            buf,(size_t)n);
    /* X-Authentik-Name
       verdict (security-65,
       src/security/
       x_authentik_name_
       security65): pure header-byte
       judgement; dispatch arm after
       X-Authentik-Jwt
       scopes it to known routes,
       400 before any handler. */
    int x_authentik_name_bad=
        tc_security65_x_authentik_name_bad(
            buf,(size_t)n);
    /* Request-line refusal (security-07, src/security/
       request_line): the first line must be exactly
       METHOD SP TARGET SP HTTP/1.0|HTTP/1.1 -- a garbage,
       missing or future version, an extra token, or
       doubled/HTAB separators served and posted before
       while a proxy may reject or normalise the line.
       Refuse 400 before any handler, on any route.
       Scanned by byte count (n); method/target bytes keep
       route_guard's 404/405, headers and body keep their
       own guards. */
    if(tc_security_request_line_bad(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "invalid request line\n");
    /* Header control-byte refusal (security-02, src/security/
       header_bytes): a NUL/VT/FF/DEL/bare-CR in a header line
       makes this C-string dispatch and any proxy disagree
       about the same request -- refuse 400 before any handler,
       on any route. Scanned by byte count (n), never by string
       search, so an embedded NUL cannot hide the terminator;
       request line and body are not scanned. */
    else if(tc_security_header_bytes_bad(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "invalid header bytes\n");
    /* Obs-fold refusal (security-03, src/security/header_fold):
       a header line starting with SP/HTAB is a continuation
       some parsers unfold into the previous value and others
       treat as a separate header -- refuse 400 before any
       handler, on any route. Scanned by byte count (n);
       SP/HTAB inside a value, the request line and the body
       are not scanned. */
    else if(tc_security_header_fold_present(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "folded header line not supported\n");
    /* Padded field-name refusal (security-04, src/security/
       header_name_pad): SP/HTAB between a header name and its
       colon ("Content-Length : 5") is honoured by trimming
       parsers and ignored by this server's line-start scans --
       refuse 400 before any handler, on any route. Scanned by
       byte count (n); pad after the colon, the request line
       and the body are not scanned. */
    else if(tc_security_header_name_pad_present(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "padded header name not supported\n");
    /* Invalid field-line refusal (security-05, src/security/
       header_field_line): a non-empty header line with no
       colon, or an empty field name, is not a field line --
       silently skipped here, read differently by a proxy.
       Refuse 400 before any handler, on any route. Scanned
       by byte count (n); the request line and body are not
       scanned. */
    else if(tc_security_header_field_line_bad(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "invalid header field line\n");
    /* Non-token field-name refusal (security-06, src/security/
       header_name_token): a field name carrying non-tchar
       bytes ("Bad Name: x", "X@Y: x") is silently skipped
       here and read differently by a proxy. Refuse 400
       before any handler, on any route. Scanned by byte
       count (n); value bytes, the request line and body are
       not scanned. */
    else if(tc_security_header_name_token_bad(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "invalid header field name\n");
    /* Host refusal (security-08, src/security/host_header):
       HTTP/1.1 requires exactly one Host with a non-empty,
       whitespace-free value (RFC 9112); a missing, duplicate
       or empty Host served and posted before while a proxy
       routes by the Host it sees or rejects the request.
       HTTP/1.0 may omit Host; duplicate/empty is refused on
       either version. Refuse 400 before any handler, on any
       route. Scanned by byte count (n); the body is not
       scanned. Shape integrity only, not authentication. */
    else if(tc_security_host_header_bad(buf,(size_t)n))
      send_resp_status(c,400,"text/plain",
                       "invalid host header\n");
    /* Expect refusal (security-09, src/security/
       expect_header): 100-continue is the only expectation
       this server understands; an empty, duplicate, list,
       parameterised or unknown Expect was silently ignored
       and posted before, though RFC 9110 requires 417 and
       a proxy may honour or reject what this server
       ignored. Refuse 417 before any handler, on any
       route. Scanned by byte count (n); the body is not
       scanned. Shape integrity only, not authentication. */
    else if(tc_security_expect_header_bad(buf,(size_t)n))
      send_resp_status(c,417,"text/plain",
                       "expectation failed\n");
    /* Cross-site Origin refusal (security-10, src/security/
       origin_guard): POST /api/post is a CORS-simple shape,
       so any page the owner visits could form-POST as "you"
       or any engineer from the owner's browser. Browsers
       always attach Origin to such a POST and a cross-site
       form cannot forge it, so an Origin authority that is
       not this request's Host (or empty/null/duplicate/
       malformed) is refused 403 before the handler. No
       Origin (curl/CLI/agents) and a same-authority Origin
       (the PAGE fetch, ngrok domain included) post exactly
       as before; reads are untouched. Scanned by byte
       count (n); the body is not scanned. Cross-site-drive
       refusal only, not authentication -- owner
       impersonation remains unsolved. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security_origin_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "cross-site origin refused\n");
    /* Fetch-Metadata refusal (security-18, src/security/
       fetch_site_security18): a browser-driven POST can
       arrive with no Origin for origin_guard to judge
       while the browser still attaches the unforgeable
       Sec-Fetch-Site; cross-site/same-site/duplicate/
       empty/unknown is refused 403 before the handler.
       No field (curl/agents) and same-origin/none (the
       PAGE fetch) post as before; reads are untouched.
       Scanned by byte count (n); the body is not
       scanned. Cross-site-drive refusal only, not
       authentication -- exact-name "you" impersonation
       remains token-dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security18_fetch_site_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "cross-site fetch refused\n");
    /* Fetch-Mode refusal (security-19, src/security/
       fetch_mode_security19): Origin/Sec-Fetch-Site
       can be stripped while the browser still attaches
       the unforgeable Sec-Fetch-Mode; a form drive-by
       is navigate, fire-and-forget fetch no-cors, an
       upgrade websocket -- those plus duplicate/empty/
       unknown are refused 403 before the handler. No
       field (curl/agents) and cors/same-origin (the
       PAGE fetch) post as before; reads untouched.
       Scanned by byte count (n); body not scanned.
       Cross-site-drive refusal only, not
       authentication -- exact-name "you" impersonation
       remains token-dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security19_fetch_mode_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "fetch mode refused\n");
    /* Fetch-Dest refusal (security-20, src/security/
       fetch_dest_security20): Origin/Site/Mode can
       be stripped while the browser still attaches
       the unforgeable Sec-Fetch-Dest; a form
       drive-by is document, an embed iframe, a
       subresource image/script -- those plus
       duplicate/empty/unknown are refused 403
       before the handler. No field (curl/agents)
       and empty (the PAGE fetch) post as before;
       reads untouched. Scanned by byte count (n);
       body not scanned. Cross-site-drive refusal
       only, not authentication -- exact-name "you"
       impersonation remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security20_fetch_dest_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "fetch dest refused\n");
    /* Fetch-User refusal (security-21, src/security/
       fetch_user_security21): Site/Mode/Dest judge
       where/how/as-what, none judges the activation
       claim; "?1" is sent only on a user-activated
       navigation, never a fetch(), so any field --
       "?1" (security-22: Mode/Dest stripped from a
       form drive-by), "?0"/"1"/duplicate/empty --
       is refused 403 before the handler. No field
       (curl/agents, the PAGE fetch) posts; reads
       untouched. Scanned by byte count (n); body not
       scanned. Forged-claim refusal only, not
       authentication -- exact-name "you"
       impersonation remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security21_fetch_user_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "fetch user refused\n");
    /* Upgrade-Insecure-Requests refusal
       (security-23, src/security/
       upgrade_insecure_requests_security23):
       Site/Mode/Dest/User judge where/how/as-
       what/activation, none judges the upgrade
       claim; "1" is sent only on a navigation,
       never a fetch(), so any field -- "1"
       (Fetch Metadata stripped from a form
       drive-by), "0"/"?1"/duplicate/empty --
       is refused 403 before the handler. No
       field (curl/agents, the PAGE fetch)
       posts; reads untouched. Scanned by byte
       count (n); body not scanned. Forged-
       claim refusal only, not authentication
       -- exact-name "you" impersonation
       remains token-dependent, not solved
       here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security23_upgrade_insecure_requests_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "upgrade-insecure-requests refused\n");
    /* Sec-Purpose refusal (security-24,
       src/security/sec_purpose_security24):
       Site/Mode/Dest/User/UIR judge where/how/
       as-what/activation/upgrade, none judges
       the speculative claim; a browser attaches
       Sec-Purpose only to a prefetch/prerender
       fetch, never a fetch() or form POST, so
       any field -- "prefetch" (Fetch Metadata
       stripped), empty/duplicate/unknown -- is
       refused 403 before the handler. No field
       (curl/agents, the PAGE fetch) posts;
       reads untouched. Scanned by byte count
       (n); body not scanned. Forged-claim
       refusal only, not authentication --
       exact-name "you" impersonation remains
       token-dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security24_sec_purpose_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "sec-purpose refused\n");
    /* Purpose refusal (security-25,
       src/security/purpose_security25):
       security-24 judges the modern Sec-Purpose
       speculative claim, none judges the legacy
       Purpose claim older browsers attach only
       to a prefetch/prerender fetch, never a
       fetch() or form POST, so any field --
       "prefetch" (modern metadata stripped),
       empty/duplicate/unknown -- is refused
       403 before the handler. No field
       (curl/agents, the PAGE fetch) posts;
       reads untouched. Scanned by byte count
       (n); body not scanned. Forged-claim
       refusal only, not authentication --
       exact-name "you" impersonation remains
       token-dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security25_purpose_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "purpose refused\n");
    /* X-Moz refusal (security-26,
       src/security/x_moz_security26):
       security-24/25 judge Sec-Purpose/Purpose,
       none judges Firefox's distinct X-Moz link
       prefetch claim, attached only to a
       speculative fetch, never a fetch() or form
       POST, so any field -- "prefetch" (modern
       metadata stripped), empty/duplicate/
       unknown -- is refused 403 before the
       handler. No field (curl/agents, the PAGE
       fetch) posts; reads untouched. Scanned by
       byte count (n); body not scanned. Forged-
       claim refusal only, not authentication --
       exact-name "you" impersonation remains
       token-dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security26_x_moz_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "x-moz refused\n");
    /* X-Purpose refusal (security-27,
       src/security/x_purpose_security27):
       security-24/25/26 judge Sec-Purpose/
       Purpose/X-Moz, none judges old Chrome's
       distinct X-Purpose prefetch/preview
       claim, attached only to a speculative
       fetch, never a fetch() or form POST, so
       any field -- "prefetch"/"preview"
       (modern metadata stripped), empty/
       duplicate/unknown -- is refused 403
       before the handler. No field (curl/
       agents, the PAGE fetch) posts; reads
       untouched. Scanned by byte count (n);
       body not scanned. Forged-claim refusal
       only, not authentication -- exact-name
       "you" impersonation remains token-
       dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security27_x_purpose_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "x-purpose refused\n");
    /* X-HTTP-Method-Override refusal
       (security-28,
       src/security/method_override_security28):
       no earlier guard judges the masquerade
       claim that lets a POST pose as
       PUT/DELETE/... to a layer honouring
       it, while this server routes on the
       request line alone, and no fetch() or
       form POST sends it, so any field --
       "PUT"/"DELETE"/"GET", empty/
       duplicate/unknown -- is refused 403
       before the handler. No field (curl/
       agents, the PAGE fetch) posts; reads
       untouched. Scanned by byte count (n);
       body not scanned. Forged-claim refusal
       only, not authentication -- exact-name
       "you" impersonation remains token-
       dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security28_method_override_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "method-override refused\n");
    /* Connection strip-claim refusal
       (security-29,
       src/security/connection_security29):
       no earlier guard judges the hop-by-hop
       list that tells an intermediary which
       fields to strip before forwarding, so
       naming Authorization/Cookie/an
       owner-token field/Host/a framing
       field there asks a layer in front to
       delete what this handler judges by,
       while this server ignores the list.
       Only absent or benign keep-alive/
       close/upgrade/te tokens post; any
       other, empty or repeated token is
       refused 403 before the handler; reads
       untouched. Scanned by byte count (n);
       body not scanned. Forged-claim refusal
       only, not authentication -- exact-name
       "you" impersonation remains token-
       dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security29_connection_bad(buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "connection refused\n");
    /* Proxy-Connection refusal (security-30,
       src/security/proxy_connection_security30):
       security-29 judges Connection but leaves
       its legacy proxy-addressed twin unjudged,
       and a layer in front may honour it and
       strip what this handler judges by, while
       this server ignores it. No legal origin
       client sends it, so any field --
       keep-alive/close, empty, duplicate, a
       sensitive strip list -- is refused 403
       before the handler; absent posts, reads
       untouched. Scanned by byte count (n);
       body not scanned. Forged-claim refusal
       only, not authentication -- exact-name
       "you" impersonation remains token-
       dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security30_proxy_connection_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "proxy-connection refused\n");
    /* Keep-Alive refusal (security-31,
       src/security/keep_alive_security31):
       security-29 bounds the Connection
       keep-alive token but leaves the
       standalone legacy Keep-Alive parameter
       field (timeout/max) unjudged, and a
       layer in front may honour it and reuse
       the connection on terms this handler
       never agreed. No legal client sends
       it, so any field -- parameters, empty,
       duplicate, junk -- is refused 403
       before the handler; absent posts,
       reads untouched. Scanned by byte
       count (n); body not scanned.
       Forged-claim refusal only, not
       authentication -- exact-name "you"
       impersonation remains token-dependent,
       not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security31_keep_alive_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "keep-alive refused\n");
    /* Proxy-Authorization refusal
       (security-32, src/security/
       proxy_authorization_security32):
       credentials addressed to a proxy hop
       must be stripped by that hop, never
       forwarded to this origin; one here
       was forwarded or probes whether the
       handler mistakes proxy credentials
       for origin authentication. No legal
       client sends it, so any field --
       Basic/Bearer, empty, duplicate,
       junk -- is refused 403 before the
       handler; absent posts, reads
       untouched. Scanned by byte count
       (n); body not scanned. Forged-claim
       refusal only, not authentication --
       exact-name "you" impersonation
       remains token-dependent, not solved
       here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security32_proxy_authorization_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "proxy-authorization refused\n");
    /* Set-Cookie refusal (security-33,
       src/security/set_cookie_security33):
       Set-Cookie is response state a server
       plants in a client, never request
       state; one here probes cookie
       injection/session fixation or a layer
       confusing response with request state.
       No legal client sends it, so any
       field -- attributed, empty, duplicate,
       junk -- is refused 403 before the
       handler; absent posts, reads
       untouched. Scanned by byte count
       (n); body not scanned. Forged-claim
       refusal only, not authentication --
       exact-name "you" impersonation remains
       token-dependent, not solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security33_set_cookie_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "set-cookie refused\n");
    /* WWW-Authenticate refusal (security-34,
       src/security/
       www_authenticate_security34):
       WWW-Authenticate is a response-only
       challenge a server issues with 401,
       never request credential state; one
       here probes forged-challenge or
       response/request confusion. No legal
       client sends it, so any field --
       Basic/Bearer, empty, duplicate,
       junk -- is refused 403 before the
       handler; absent posts, reads
       untouched. Scanned by byte count
       (n); body not scanned. Forged-claim
       refusal only, not authentication --
       exact-name "you" impersonation
       remains token-dependent, not solved
       here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security34_www_authenticate_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "www-authenticate refused\n");
    /* Proxy-Authenticate refusal
       (security-35, src/security/
       proxy_authenticate_security35):
       Proxy-Authenticate is a response-only
       challenge a proxy issues with 407,
       never origin request state; one here
       probes forged proxy-challenge or
       proxy/origin confusion. No legal
       client sends it, so any field --
       Basic/Bearer, empty, duplicate,
       junk -- is refused 403 before the
       handler; absent posts, reads
       untouched. Scanned by byte count
       (n); body not scanned. Forged-claim
       refusal only, not authentication --
       exact-name "you" impersonation
       remains token-dependent, not solved
       here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security35_proxy_authenticate_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "proxy-authenticate refused\n");
    /* Via refusal (security-36,
       src/security/via_security36): Via
       is the proxy-chain field an
       intermediary appends, never origin
       request state; one here forges a
       hop claim or probes proxy/origin
       confusion. No legal client sends
       it, so any field -- chain, empty,
       duplicate, junk -- is refused 403
       before the handler; absent posts,
       reads untouched. Scanned by byte
       count (n); body not scanned.
       Forged-claim refusal only, not
       authentication -- exact-name
       "you" impersonation remains
       token-dependent, not solved
       here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security36_via_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "via refused\n");
    /* Proxy refusal (security-37,
       src/security/proxy_security37):
       Proxy is the httpoxy field a
       client uses to name its own
       proxy hop, never origin request
       state; one here probes whether a
       layer honours a client-named
       proxy or confuses proxy with
       origin state. No legal client
       sends it, so any field -- URL,
       empty, duplicate, junk -- is
       refused 403 before the handler;
       absent posts, reads untouched.
       Scanned by byte count (n); body
       not scanned. Forged-claim
       refusal only, not authentication
       -- exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security37_proxy_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "proxy refused\n");
    /* X-Original-URL refusal
       (security-38, src/security/
       x_original_url_security38):
       X-Original-URL is the rewrite
       field a front layer stamps with
       the pre-rewrite URL, never
       origin request state; one here
       claims a different original path
       than asked for, or probes
       rewrite/origin confusion. No
       legal client sends it, so any
       field -- path, full URL, empty,
       duplicate, junk -- is refused
       403 before the handler; absent
       posts, reads untouched. Scanned
       by byte count (n); body not
       scanned. Forged-claim refusal
       only, not authentication --
       exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security38_x_original_url_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "x-original-url refused\n");
    /* X-Rewrite-URL refusal
       (security-39, src/security/
       x_rewrite_url_security39):
       X-Rewrite-URL is the rewrite
       field a front layer stamps with
       the rewritten URL, never
       origin request state; one here
       claims a different rewritten
       path than asked for, or probes
       rewrite/origin confusion. No
       legal client sends it, so any
       field -- path, full URL, empty,
       duplicate, junk -- is refused
       403 before the handler; absent
       posts, reads untouched. Scanned
       by byte count (n); body not
       scanned. Forged-claim refusal
       only, not authentication --
       exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security39_x_rewrite_url_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "x-rewrite-url refused\n");
    /* X-Remote-User refusal
       (security-40, src/security/
       x_remote_user_security40):
       X-Remote-User is the identity
       field a front auth layer stamps
       with the authenticated username,
       never origin request state; one
       here claims an authenticated
       identity it did not prove, or
       probes auth/origin confusion.
       No legal client sends it, so any
       field -- username, email, empty,
       duplicate, junk -- is refused
       403 before the handler; absent
       posts, reads untouched. Scanned
       by byte count (n); body not
       scanned. Forged-claim refusal
       only, not authentication --
       exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security40_x_remote_user_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "x-remote-user refused\n");
    /* X-Forwarded-User refusal
       (security-41, src/security/
       x_forwarded_user_security41):
       X-Forwarded-User is the identity
       field a forward-auth layer
       (oauth2-proxy, Traefik
       forwardAuth) stamps with the
       authenticated username, never
       origin request state; one here
       claims an authenticated identity
       it did not prove, or probes
       auth/origin confusion. No legal
       client sends it -- the ngrok
       tunnels stamp only forwarded-
       for/proto/host, never a user --
       so any field -- username, email,
       empty, duplicate, junk -- is
       refused 403 before the handler;
       absent posts, reads untouched.
       Scanned by byte count (n); body
       not scanned. Forged-claim
       refusal only, not authentication
       -- exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security41_x_forwarded_user_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "x-forwarded-user refused\n");
    /* Remote-User refusal
       (security-42, src/security/
       remote_user_security42):
       Remote-User is the bare
       identity field a forward-auth
       layer (Authelia and friends)
       stamps with the authenticated
       username, never origin request
       state; one here claims an
       authenticated identity it did
       not prove, or probes
       auth/origin confusion. No legal
       client sends it -- the ngrok
       tunnels stamp only forwarded-
       for/proto/host, never a user --
       so any field -- username, email,
       empty, duplicate, junk -- is
       refused 403 before the handler;
       absent posts, reads untouched.
       Scanned by byte count (n); body
       not scanned. Forged-claim
       refusal only, not authentication
       -- exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security42_remote_user_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "remote-user refused\n");
    /* Remote-Groups refusal
       (security-43, src/security/
       remote_groups_security43):
       Remote-Groups is the group-list
       companion a forward-auth layer
       (Authelia and friends) stamps
       beside Remote-User, never origin
       request state; one here claims
       group membership it did not
       prove, or probes auth/origin
       confusion. No legal client sends
       it -- the ngrok tunnels stamp
       only forwarded-for/proto/host,
       never a group list -- so any
       field -- one group, comma list,
       empty, duplicate, junk -- is
       refused 403 before the handler;
       absent posts, reads untouched.
       Scanned by byte count (n); body
       not scanned. Forged-claim
       refusal only, not authentication
       -- exact-name "you" impersonation
       remains token-dependent, not
       solved here. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_security43_remote_groups_bad(
                buf,(size_t)n))
      send_resp_status(c,403,"text/plain",
                       "remote-groups refused\n");
    /* Declared media-type refusal (api-12,
       src/api/post_content_type): a body declared as
       JSON/plain/multipart was silently misread as form
       fields; declared non-form (empty/duplicate too)
       is 415 before the handler, nothing lands; absent
       and the declared form type post as before. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_api_post_content_type_bad(buf,(size_t)n))
      send_resp_status(c,415,"text/plain",
                       "unsupported media type\n");
    /* Declared content-coding refusal (api-18,
       src/api/content_encoding_api18): a body
       declared gzip/deflate/br was silently
       misread as raw form fields; any coding
       other than a single identity (list, empty
       or duplicate too) is 415 before the
       handler, nothing lands; absent and
       identity post as before. */
    else if(route_ok(method,target,"/api/post","POST")
            &&tc_api_content_encoding_bad_api18(
                buf,(size_t)n))
      send_resp_status(c,415,"text/plain",
                       "unsupported content-encoding\n");
    /* Declared Accept refusal (api-19,
       src/api/accept_api19): page routes offer
       text/html and /api routes text/plain, but
       a json-only Accept (or a specific q=0
       exclusion) was silently handed a type the
       client said it cannot use. Refuse 406
       before the handler, nothing lands; absent,
       wildcard and the exact offered type
       answer as before. Unknown routes keep
       their 404/405. */
    else if(((route_ok(method,target,"/","GET")
              ||route_ok(method,target,"/index","GET")
              ||route_ok(method,target,
                         "/index.html","GET"))
             &&tc_api_accept_bad_api19(
                 buf,(size_t)n,"text/html"))
            ||((route_ok(method,target,
                         "/api/post","POST")
                ||route_ok(method,target,
                           "/api/wait","GET")
                ||route_ok(method,target,
                           "/api/messages","GET")
                ||route_ok(method,target,
                           "/api/message-times","GET")
                ||route_ok(method,target,
                           "/api/rooms","GET")
                ||route_ok(method,target,
                           "/api/agents","GET")
                ||route_ok(method,target,
                           "/api/tasks","GET"))
               &&tc_api_accept_bad_api19(
                   buf,(size_t)n,"text/plain")))
      send_resp_status(c,406,"text/plain",
                       "not acceptable\n");
    /* Declared Accept-Encoding refusal
       (api-22, src/api/accept_encoding_api22):
       this server only sends identity, so a
       client excluding identity (identity;q=0,
       or *;q=0 with no identity entry) was
       silently handed the coding it excluded.
       Refuse 406 before the handler, nothing
       lands; absent, empty, other-codings and
       identity-accepting lists answer as
       before. Unknown routes keep 404/405. */
    else if(accept_encoding_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,406,"text/plain",
                       "not acceptable\n");
    /* Declared Accept-Language refusal
       (api-23, src/api/accept_language_api23):
       the server-authored representation is
       English, so a client explicitly
       excluding English (en;q=0, or *;q=0
       with no en entry) was silently handed
       the language it excluded. Refuse 406
       before the handler, nothing lands;
       absent, empty, other-languages and
       English-accepting lists answer as
       before. Unknown routes keep 404/405. */
    else if(accept_language_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,406,"text/plain",
                       "not acceptable\n");
    /* Declared Accept-Charset refusal
       (api-24, src/api/accept_charset_api24):
       the representation is UTF-8, so a
       client explicitly excluding UTF-8
       (utf-8;q=0, or *;q=0 with no utf-8
       entry) was silently handed the
       charset it excluded. Refuse 406
       before the handler, nothing lands;
       absent, empty, other-charsets and
       UTF-8-accepting lists answer as
       before. Unknown routes keep 404/405. */
    else if(accept_charset_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,406,"text/plain",
                       "not acceptable\n");
    /* Declared Cache-Control refusal
       (api-25, src/api/cache_control_api25):
       every response is no-store, so no
       stored response exists, yet an
       only-if-cached client (RFC 9111
       5.2.1.7: only a stored response,
       else 504) was silently handed a
       fresh origin response and a POST
       landed. Refuse 504 before the
       handler, nothing lands; absent,
       empty and other directives answer
       as before. Unknown routes keep
       404/405. */
    else if(cache_control_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,504,"text/plain",
                       "no stored response\n");
    /* Declared Content-Digest refusal
       (api-27, src/api/content_digest_api27):
       a declared request-content digest
       (RFC 9530) was silently ignored and
       a POST landed unverified, though
       this server computes no digest it
       could check against. Refuse 400
       before the handler, nothing lands;
       absent and empty fields answer as
       before. Unknown routes keep
       404/405. */
    else if(content_digest_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported content digest\n");
    /* Declared Prefer refusal
       (api-28, src/api/prefer_api28):
       a declared handling preference
       (RFC 7240) was silently ignored
       and a POST landed, though this
       server honours no preference it
       could apply. Refuse 400 before
       the handler, nothing lands;
       absent and empty fields answer as
       before. Unknown routes keep
       404/405. */
    else if(prefer_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported prefer\n");
    /* Declared If-Match refusal (api-20,
       src/api/if_match_api20): a specific
       entity-tag precondition was silently
       ignored and a POST landed, though this
       server issues no ETag so the tag can
       never match. Refuse 412 (malformed 400)
       before the handler, nothing lands;
       absent and a single star answer as
       before. Unknown routes keep 404/405. */
    else if(if_match_v
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,if_match_v,"text/plain",
                       if_match_v==400
                         ?"invalid if-match\n"
                         :"precondition failed\n");
    /* Declared If-Unmodified-Since refusal
       (api-26, src/api/if_unmodified_since_api26):
       a valid HTTP-date precondition was
       silently ignored and a POST landed,
       though no Last-Modified validator is
       issued and every known route is
       dynamic, so unmodified-since can
       never be proven. Refuse 412 before
       the handler, nothing lands; absent,
       If-Match-shadowed and not-a-date
       values (RFC 9110 13.1.4/13.2.2)
       answer as before. Unknown routes
       keep 404/405. */
    else if(if_unmodified_since_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,412,"text/plain",
                       "precondition failed\n");
    /* Declared If-None-Match refusal (api-21,
       src/api/if_none_match_api21): a star
       precondition was silently ignored and a
       POST landed / a GET re-sent the body,
       though every known route has a current
       representation. Refuse 304 on GET/HEAD
       (empty body), 412 on POST (nothing
       lands), malformed 400, before the
       handler; absent and specific tags (never
       matching, no ETag issued) answer as
       before. Unknown routes keep 404/405. */
    else if(if_none_match_v
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,if_none_match_v,"text/plain",
                       if_none_match_v==304
                         ?""
                         :if_none_match_v==400
                           ?"invalid if-none-match\n"
                           :"precondition failed\n");
    /* Declared If-Modified-Since refusal
       (api-29, src/api/if_modified_since_api29):
       a valid HTTP-date precondition on
       GET/HEAD was silently ignored and
       200 served, though no Last-Modified
       validator is issued and every known
       route is dynamic, so neither 304
       nor an honest "modified" can be
       claimed. Refuse 400 before the
       handler; absent, If-None-Match-
       shadowed, not-a-date and non-GET
       shapes (RFC 9110 13.1.3/13.2.2)
       answer as before, and a POST
       carrying it lands. Unknown routes
       keep 404/405. */
    else if(if_modified_since_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported if-modified-since\n");
    /* Declared Range refusal (api-30,
       src/api/range_api30): a valid byte
       range set on GET/HEAD was silently
       ignored and the full 200 served,
       though no partial content, no
       Content-Range and no multipart
       ranges are implemented and every
       known route is dynamic. Refuse 400
       before the handler; absent,
       If-Range-shadowed, unknown-unit,
       invalid and non-GET shapes
       (RFC 9110 14.2) answer as before,
       and a POST carrying it lands.
       Unknown routes keep 404/405. */
    else if(range_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported range\n");
    /* Declared Trailer refusal (api-31,
       src/api/trailer_api31): a valid
       field-name list declares trailer
       fields (RFC 9110 6.5.1) that can
       never arrive here -- no chunked
       coding, no trailer section read --
       yet it was silently ignored. Refuse
       400 before the handler, so a refused
       POST lands nothing; absent, empty
       and not-a-field-name-list shapes
       answer as before. Unknown routes
       keep 404/405. */
    else if(trailer_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported trailer\n");
    /* Declared Upgrade refusal (api-32,
       src/api/upgrade_api32): a valid
       protocol list asks to switch this
       connection to another protocol
       (RFC 9110 7.8) that this HTTP-only
       origin never speaks -- no 101, no
       WebSocket or h2c handler -- yet it
       was silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-a-protocol-list shapes
       answer as before. Unknown routes
       keep 404/405. */
    else if(upgrade_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported upgrade\n");
    /* Declared Want-Content-Digest refusal
       (api-33, src/api/
       want_content_digest_api33): a valid
       preference dictionary with a
       positive preference asks for a
       Content-Digest of the response
       (RFC 9530) that this origin never
       computes or sends, yet it was
       silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty,
       all-zero and not-a-dictionary
       shapes answer as before. Unknown
       routes keep 404/405. */
    else if(want_content_digest_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported want-content-digest\n");
    /* Declared Sec-WebSocket-Key refusal
       (api-34, src/api/
       sec_websocket_key_api34): a valid
       handshake nonce asks for a 101
       WebSocket switch (RFC 6455 4.1)
       that this HTTP-only origin never
       answers -- no Sec-WebSocket-Accept,
       no WebSocket handler -- yet it was
       silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-a-valid-key shapes answer
       as before. Unknown routes keep
       404/405. */
    else if(sec_websocket_key_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported sec-websocket-key\n");
    /* Declared Sec-WebSocket-Version refusal
       (api-35, src/api/
       sec_websocket_version_api35): a
       declared handshake protocol version
       asks for a 101 WebSocket switch
       (RFC 6455 4.1) that this HTTP-only
       origin never answers -- no
       WebSocket handler -- yet it was
       silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-one-decimal-version shapes
       answer as before. Unknown routes
       keep 404/405. */
    else if(sec_websocket_version_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported sec-websocket-version\n");
    /* Declared Sec-WebSocket-Protocol refusal
       (api-36, src/api/
       sec_websocket_protocol_api36): a
       declared subprotocol list asks this
       origin to select one in a 101
       WebSocket handshake (RFC 6455 4.1)
       that this HTTP-only origin never
       answers -- no subprotocol selected,
       no WebSocket handler -- yet it was
       silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-a-valid-list shapes answer
       as before. Unknown routes keep
       404/405. */
    else if(sec_websocket_protocol_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported sec-websocket-protocol\n");
    /* Declared Sec-WebSocket-Extensions refusal
       (api-37, src/api/
       sec_websocket_extensions_api37): a
       declared extension list asks this
       origin to confirm one in a 101
       WebSocket handshake (RFC 6455 4.1)
       that this HTTP-only origin never
       answers -- no extension confirmed,
       no WebSocket handler -- yet it was
       silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-a-valid-list shapes answer
       as before. Unknown routes keep
       404/405. */
    else if(sec_websocket_extensions_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported sec-websocket-extensions\n");
    /* Declared Sec-WebSocket-Accept refusal
       (api-38, src/api/
       sec_websocket_accept_api38): a
       declared accept proof is the
       response-only SHA-1 proof a server
       sends in a 101 WebSocket handshake
       (RFC 6455 4.2.2) that this HTTP-only
       origin never answers -- no proof
       issued, no WebSocket handler -- yet
       it was silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-a-valid-proof shapes answer
       as before. Unknown routes keep
       404/405. */
    else if(sec_websocket_accept_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported sec-websocket-accept\n");
    /* Declared Early-Data refusal
       (api-39, src/api/early_data_api39):
       Early-Data: 1 (RFC 8470) declares
       a request forwarded from TLS 1.3
       0-RTT early data that may be a
       replay, and this origin terminates
       no TLS, accepts no early data and
       has no replay defence -- a replayed
       POST would land twice -- yet it
       was silently ignored. Refuse 400
       before the handler, so a refused
       POST lands nothing; absent, empty
       and not-exactly-"1" shapes answer
       as before. Unknown routes keep
       404/405. */
    else if(early_data_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported early-data\n");
    /* Declared Signature-Input refusal
       (api-40, src/api/signature_input_api40):
       Signature-Input (RFC 9421) declares
       the covered components and parameters
       of an HTTP Message Signature, and this
       origin holds no signing keys and
       verifies no message signature -- yet
       it was silently ignored, serving the
       request as if a signature had been
       checked. Refuse 400 before the
       handler, so a refused POST lands
       nothing; absent and empty shapes
       answer as before. Unknown routes
       keep 404/405. */
    else if(signature_input_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported signature-input\n");
    /* Declared TE refusal
       (api-41, src/api/te_api41):
       TE (RFC 9110 10.1.4) lists the
       transfer codings the sender will
       accept in the response, and this
       origin applies no transfer coding
       and sends no trailer section --
       yet a TE naming gzip or another
       coding was silently ignored,
       serving the request as if that
       framing negotiation had been
       honoured. Refuse 400 before the
       handler, so a refused POST lands
       nothing; absent, empty and
       trailers-only shapes answer as
       before. Unknown routes keep
       404/405. */
    else if(te_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported te\n");
    /* Declared Signature refusal
       (api-42, src/api/signature_api42):
       Signature (RFC 9421) carries the
       signature bytes of an HTTP Message
       Signature, the bare companion
       api-40 left inert, and this origin
       holds no signing keys and verifies
       no message signature -- yet it was
       silently ignored, serving the
       request as if a signature had been
       checked. Refuse 400 before the
       handler, so a refused POST lands
       nothing; absent and empty shapes
       answer as before. Unknown routes
       keep 404/405. */
    else if(signature_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported signature\n");
    /* Declared Repr-Digest refusal
       (api-43, src/api/repr_digest_api43):
       Repr-Digest (RFC 9530), left inert
       by api-27/api-33, declares a
       representation digest this origin
       never computes or verifies -- yet
       it was silently ignored. Refuse
       400 before the handler, refused
       POST lands nothing; absent/empty
       as before, unknown routes 404. */
    else if(repr_digest_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported repr-digest\n");
    /* Declared Want-Repr-Digest refusal
       (api-44, src/api/want_repr_digest_api44):
       Want-Repr-Digest (RFC 9530), left
       inert by api-33/api-43, asks for a
       representation digest this origin
       never sends -- yet it was silently
       ignored. Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/all-zero as
       before, unknown routes 404. */
    else if(want_repr_digest_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported want-repr-digest\n");
    /* Declared HTTP2-Settings refusal
       (api-45, src/api/http2_settings_api45):
       HTTP2-Settings (RFC 9113 3.2), left
       inert by api-32, declares h2c SETTINGS
       this origin never applies -- yet it
       was silently ignored. Refuse 400
       before the handler, refused POST
       lands nothing; absent/empty/invalid
       as before, unknown routes 404. */
    else if(http2_settings_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported http2-settings\n");
    /* Declared Content-MD5 refusal
       (api-46, src/api/content_md5_api46):
       Content-MD5 (RFC 1864), left inert
       by api-27, declares a body MD5 this
       origin never checks -- yet it was
       silently ignored. Refuse 400
       before the handler, refused POST
       lands nothing; absent/empty/invalid
       as before, unknown routes 404. */
    else if(content_md5_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported content-md5\n");
    /* Declared Want-Digest refusal
       (api-47, src/api/want_digest_api47):
       Want-Digest (RFC 3230), left inert
       by api-33, asks for a response
       Digest this origin never sends --
       yet it was silently ignored.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/all-q=0/invalid as
       before, unknown routes 404. */
    else if(want_digest_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported want-digest\n");
    /* Declared A-IM refusal
       (api-48, src/api/a_im_api48):
       A-IM (RFC 3229) asks for a
       delta against a base instance
       this origin never holds or
       sends -- yet it was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/empty/
       all-q=0/invalid as before,
       unknown routes 404. */
    else if(a_im_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported a-im\n");
    /* Declared Delta-Base refusal
       (api-49, src/api/
       delta_base_api49): Delta-Base
       (RFC 3229) names a base
       instance for a delta this
       origin never holds or sends
       -- yet it was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/empty/
       invalid as before, unknown
       routes 404. */
    else if(delta_base_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported delta-base\n");
    /* Declared Lock-Token refusal
       (api-50, src/api/
       lock_token_api50): Lock-Token
       (RFC 4918) names a WebDAV
       lock this origin never takes
       or holds -- yet it was
       silently ignored. Refuse 400
       before the handler, refused
       POST lands nothing; absent/
       empty/invalid as before,
       unknown routes 404. */
    else if(lock_token_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported lock-token\n");
    /* Declared Depth refusal
       (api-51, src/api/
       depth_api51): Depth
       (RFC 4918) scopes WebDAV
       recursion over collections
       this origin never holds
       -- yet it was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/
       empty/invalid as before,
       unknown routes 404. */
    else if(depth_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported depth\n");
    /* Declared Timeout refusal
       (api-52, src/api/
       timeout_api52): Timeout
       (RFC 4918) asks a lock
       lifetime this origin never
       grants -- yet it was
       silently ignored. Refuse
       400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as
       before, unknown 404. */
    else if(timeout_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported timeout\n");
    /* Declared If refusal
       (api-53, src/api/if_api53):
       If (RFC 4918) makes the
       request conditional on a
       lock token or etag this
       origin never evaluates --
       yet it was silently ignored.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/
       invalid as before, unknown
       404. */
    else if(if_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported if\n");
    /* Declared Overwrite refusal
       (api-54, src/api/overwrite_api54):
       Overwrite (RFC 4918) tells
       COPY/MOVE whether a
       destination may be replaced
       -- no such resource here,
       yet it was silently ignored.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/
       invalid as before, unknown
       404. */
    else if(overwrite_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported overwrite\n");
    /* Declared Destination refusal
       (api-55, src/api/
       destination_api55):
       Destination (RFC 4918) tells
       COPY/MOVE where a resource
       is to go -- no such resource
       here, yet it was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/empty/
       invalid as before, unknown
       404. */
    else if(destination_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported destination\n");
    /* Declared Apply-To-Redirect-Ref
       refusal (api-56, src/api/
       apply_to_redirect_ref_api56):
       Apply-To-Redirect-Ref (RFC
       4437) tells WebDAV whether a
       method acts on a redirect
       reference itself or its
       target -- neither exists
       here, yet it was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/empty/
       invalid as before, unknown
       404. */
    else if(apply_to_redirect_ref_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported apply-to-redirect-ref\n");
    /* Declared Position refusal
       (api-57, src/api/
       position_api57): Position
       (RFC 3648) tells WebDAV
       where a new member sits in
       a collection ordering -- no
       ordered collection here, yet
       it was silently ignored.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/
       invalid as before, unknown
       404. */
    else if(position_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported position\n");
    /* Declared Ordering-Type
       refusal (api-58, src/api/
       ordering_type_api58):
       Ordering-Type (RFC 3648
       sec 5.1) declares a
       collection ordering
       semantics as an
       absoluteURI -- no ordered
       collection here, yet it
       was silently ignored.
       Refuse 400 before the
       handler, refused POST
       lands nothing; absent/
       empty/invalid as before,
       unknown 404. */
    else if(ordering_type_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported ordering-type\n");
    /* Declared Schedule-Reply
       refusal (api-59, src/api/
       schedule_reply_api59):
       Schedule-Reply (RFC 6638
       sec 8.1) declares whether
       a scheduling reply message
       ought to be sent, exactly
       T or F -- no CalDAV
       scheduling here, yet it
       was silently ignored.
       Refuse 400 before the
       handler, refused POST
       lands nothing; absent/
       empty/invalid as before,
       unknown 404. */
    else if(schedule_reply_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported schedule-reply\n");
    /* Declared If-Schedule-Tag-Match
       refusal (api-60, src/api/
       if_schedule_tag_match_api60):
       If-Schedule-Tag-Match (RFC
       6638 sec 8.3) makes a method
       conditional on one quoted
       schedule-tag -- no CalDAV
       scheduling here, yet it was
       silently ignored. Refuse 400
       before the handler, refused
       POST lands nothing; absent/
       empty/invalid as before,
       unknown 404. */
    else if(if_schedule_tag_match_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported if-schedule-tag-match\n");
    /* Declared Schedule-Tag
       refusal (api-61, src/api/
       schedule_tag_api61):
       Schedule-Tag (RFC 6638 sec
       8.2) is a response field
       carrying one quoted
       schedule-tag -- no CalDAV
       scheduling here, yet a
       request copy was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/
       empty/invalid as before,
       unknown 404. */
    else if(schedule_tag_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported schedule-tag\n");
    /* Declared CalDAV-Timezones
       refusal (api-62, src/api/
       caldav_timezones_api62):
       CalDAV-Timezones (RFC 7809
       sec 7.1) chooses whether
       VTIMEZONE data returns with
       iCalendar data -- no CalDAV
       here, yet it was silently
       ignored. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/
       empty/invalid as before,
       unknown 404. */
    else if(caldav_timezones_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported caldav-timezones\n");
    /* Declared Brief refusal
       (api-63, src/api/
       brief_api63): Brief (RFC
       8144 Appendix A) asks for a
       brief WebDAV response -- no
       WebDAV here, yet it was
       silently ignored. Refuse
       400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as
       before, unknown 404. */
    else if(brief_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported brief\n");
    /* Declared Originator refusal
       (api-64, src/api/
       originator_api64): Originator
       names the CalDAV scheduling
       sender -- no CalDAV here,
       yet it was silently ignored.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid
       as before, unknown 404. */
    else if(originator_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "unsupported originator\n");
    /* X-Forwarded-Email refusal
       (security-44, src/security/
       x_forwarded_email_security44):
       the email companion a forward-
       auth layer stamps beside
       X-Forwarded-User, never origin
       request state; a readable
       address here claims an
       authenticated identity it did
       not prove. Refuse 400 before
       the handler, refused POST lands
       nothing; absent/empty/invalid
       as before, unknown routes 404,
       tunnel forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_forwarded_email_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-email refused\n");
    /* X-Forwarded-Groups refusal
       (security-45, src/security/
       x_forwarded_groups_security45):
       the group list a forward-auth
       layer stamps beside
       X-Forwarded-User/-Email, never
       origin request state; a
       readable list here claims
       membership it did not prove.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as before,
       unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_forwarded_groups_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-groups refused\n");
    /* X-Auth-Request-User refusal
       (security-46, src/security/
       x_auth_request_user_security46):
       the authenticated user
       oauth2-proxy stamps, distinct
       from X-Forwarded-User/-Groups,
       never origin request state; a
       readable name here claims an
       identity it did not prove.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as before,
       unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_auth_request_user_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-auth-request-user refused\n");
    /* X-Auth-Request-Email refusal
       (security-47, src/security/
       x_auth_request_email_security47):
       the authenticated email
       oauth2-proxy stamps beside
       X-Auth-Request-User, distinct
       from X-Forwarded-Email, never
       origin request state; a
       readable email here claims an
       account it did not prove.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as before,
       unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_auth_request_email_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-auth-request-email refused\n");
    /* X-Auth-Request-Groups refusal
       (security-48, src/security/
       x_auth_request_groups_security48):
       the authenticated group list
       oauth2-proxy stamps beside
       X-Auth-Request-User/-Email,
       distinct from X-Forwarded-Groups,
       never origin request state; a
       readable list here claims
       membership it did not prove.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as before,
       unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_auth_request_groups_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-auth-request-groups refused\n");
    /* X-Auth-Request-Preferred-Username
       refusal (security-49, src/security/
       x_auth_request_preferred_username_
       security49): the display name
       oauth2-proxy stamps beside
       X-Auth-Request-User/-Email/-Groups,
       never origin request state; a
       readable name here claims an
       authenticated identity it did not
       prove. Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid as
       before, unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_auth_request_preferred_username_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-auth-request-preferred-username refused\n");
    /* X-Auth-Request-Access-Token
       refusal (security-50, src/security/
       x_auth_request_access_token_
       security50): the credential
       oauth2-proxy stamps beside
       X-Auth-Request-User/-Email/-Groups/
       -Preferred-Username, never origin
       request state; a readable token
       here claims an authenticated
       identity it did not prove and
       leaks a credential. Refuse 400
       before the handler, refused POST
       lands nothing; absent/empty/
       invalid as before, unknown routes
       404, tunnel forwarded-for/proto/
       host untouched. Fixed answer,
       value never echoed. Forged-claim
       refusal only, not authentication. */
    else if(x_auth_request_access_token_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-auth-request-access-token refused\n");
    /* X-Auth-Request-Id-Token
       refusal (security-51, src/security/
       x_auth_request_id_token_
       security51): the OIDC ID token
       oauth2-proxy stamps beside
       X-Auth-Request-User/-Email/-Groups/
       -Preferred-Username/-Access-Token,
       never origin request state; a
       readable ID token here claims an
       authenticated identity it did not
       prove and leaks a credential.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as before,
       unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Fixed answer, value
       never echoed. Forged-claim
       refusal only, not authentication. */
    else if(x_auth_request_id_token_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-auth-request-id-token refused\n");
    /* X-Forwarded-Preferred-Username
       refusal (security-52, src/security/
       x_forwarded_preferred_username_
       security52): the display name
       oauth2-proxy's forwarded mode
       stamps beside X-Forwarded-User/
       -Email/-Groups, distinct from the
       auth-request stamp (security-49),
       never origin request state; a
       readable name here claims an
       authenticated identity it did not
       prove. Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid as
       before, unknown routes 404,
       tunnel forwarded-for/proto/host
       untouched. Forged-claim refusal
       only, not authentication. */
    else if(x_forwarded_preferred_username_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-preferred-username refused\n");
    /* Remote-Email refusal
       (security-53, src/security/
       remote_email_security53): the
       email Authelia's forward-auth
       stamps beside Remote-User/
       Remote-Groups, distinct from the
       forwarded/auth-request email
       stamps (security-44/47), never
       origin request state; a readable
       address here claims an
       authenticated identity it did not
       prove. Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid as
       before, unknown routes 404,
       tunnel forwarded-for/proto/host
       untouched. Fixed answer, value
       never echoed. Forged-claim
       refusal only, not authentication. */
    else if(remote_email_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "remote-email refused\n");
    /* Remote-Name refusal
       (security-54, src/security/
       remote_name_security54): the
       display name Authelia's
       forward-auth stamps beside
       Remote-User/Remote-Groups/
       Remote-Email (security-42/43/
       53), never origin request
       state; a readable name here
       claims an authenticated
       identity it did not prove.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid
       as before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(remote_name_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "remote-name refused\n");
    /* X-Forwarded-Name refusal
       (security-55, src/security/
       x_forwarded_name_security55):
       the display name a forward-
       auth layer stamps beside
       X-Forwarded-User/Email/
       Groups/Preferred-Username
       (security-41/44/45/52), never
       origin request state; a
       readable name here claims an
       authenticated identity it did
       not prove. Refuse 400 before
       the handler, refused POST
       lands nothing; absent/empty/
       invalid as before, unknown
       routes 404, tunnel forwarded-
       for/proto/host untouched.
       Fixed answer, value never
       echoed. Forged-claim refusal
       only, not authentication. */
    else if(x_forwarded_name_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-name refused\n");
    /* X-Forwarded-Roles refusal
       (security-56, src/security/
       x_forwarded_roles_security56):
       the role list a forward-auth
       layer stamps beside
       X-Forwarded-User/Email/
       Groups/Preferred-Username/
       Name (security-41/44/45/52/
       55), never origin request
       state; a readable role list
       here claims a privilege it
       did not prove. Refuse 400
       before the handler, refused
       POST lands nothing; absent/
       empty/invalid as before,
       unknown routes 404, tunnel
       forwarded-for/proto/host
       untouched. Fixed answer,
       value never echoed. Forged-
       claim refusal only, not
       authentication. */
    else if(x_forwarded_roles_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-roles refused\n");
    /* X-Forwarded-Access-Token
       refusal (security-57,
       src/security/
       x_forwarded_access_token_
       security57): the credential a
       forward-auth layer stamps
       beside X-Forwarded-User/
       Email/Groups/Preferred-
       Username/Name/Roles
       (security-41/44/45/52/55/56),
       never origin request state; a
       readable token here claims an
       identity it did not prove.
       Refuse 400 before the handler,
       refused POST lands nothing;
       absent/empty/invalid as
       before, unknown routes 404,
       tunnel forwarded-for/proto/
       host untouched. Fixed answer,
       value never echoed. Forged-
       claim refusal only, not
       authentication. */
    else if(x_forwarded_access_token_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-access-token refused\n");
    /* X-Forwarded-Id-Token
       refusal (security-58,
       src/security/
       x_forwarded_id_token_
       security58): the OIDC identity
       assertion a forward-auth layer
       stamps beside X-Forwarded-
       User/Email/Groups/Preferred-
       Username/Name/Roles/Access-
       Token (security-41/44/45/52/
       55/56/57), never origin
       request state; a readable ID
       token here claims an identity
       it did not prove. Refuse 400
       before the handler, refused
       POST lands nothing;
       absent/empty/invalid as
       before, unknown routes 404,
       tunnel forwarded-for/proto/
       host untouched. Fixed answer,
       value never echoed. Forged-
       claim refusal only, not
       authentication. */
    else if(x_forwarded_id_token_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-id-token refused\n");
    /* X-Forwarded-Subject
       refusal (security-59,
       src/security/
       x_forwarded_subject_
       security59): the subject
       identifier a forward-auth
       layer stamps beside
       X-Forwarded-User/Email/
       Groups/Preferred-Username/
       Name/Roles/Access-Token/
       Id-Token (security-41/44/45/
       52/55/56/57/58), never origin
       request state; a readable
       subject here claims a
       principal it did not prove.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid
       as before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_forwarded_subject_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-forwarded-subject refused\n");
    /* X-Authentik-Username
       refusal (security-60,
       src/security/
       x_authentik_username_
       security60): the principal
       an authentik forward-auth
       outpost stamps beside its
       Groups/Email/Name/Uid/Jwt
       stamps, never origin
       request state; a readable
       username here claims a
       principal it did not prove.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid
       as before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_authentik_username_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-authentik-username refused\n");
    /* X-Authentik-Email
       refusal (security-61,
       src/security/
       x_authentik_email_
       security61): the account
       email an authentik forward-
       auth outpost stamps beside
       its Username/Groups/Name/
       Uid/Jwt stamps, never origin
       request state; a readable
       email here claims an
       account it did not prove.
       Refuse 400 before the
       handler, refused POST lands
       nothing; absent/empty/invalid
       as before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_authentik_email_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-authentik-email refused\n");
    /* X-Authentik-Groups
       refusal (security-62,
       src/security/
       x_authentik_groups_
       security62): the group list
       an authentik forward-auth
       outpost stamps beside its
       Username/Email/Name/Uid/Jwt
       stamps, never origin
       request state; a readable
       group list here claims
       membership it did not
       prove. Refuse 400 before
       the handler, refused POST
       lands nothing;
       absent/empty/invalid as
       before, unknown routes 404,
       tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_authentik_groups_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-authentik-groups refused\n");
    /* X-Authentik-Uid
       refusal (security-63,
       src/security/
       x_authentik_uid_
       security63): the stable
       user id an authentik
       forward-auth outpost
       stamps beside its
       Username/Email/Groups/
       Name/Jwt stamps, never
       origin request state; a
       readable uid here claims
       a principal it did not
       prove. Refuse 400 before
       the handler, refused POST
       lands nothing;
       absent/empty/invalid as
       before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_authentik_uid_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-authentik-uid refused\n");
    /* X-Authentik-Jwt
       refusal (security-64,
       src/security/
       x_authentik_jwt_
       security64): the signed
       JWT an authentik
       forward-auth outpost
       stamps beside its
       Username/Email/Groups/
       Uid/Name stamps, never
       origin request state; a
       readable JWT here claims
       a principal it did not
       prove. Refuse 400 before
       the handler, refused POST
       lands nothing;
       absent/empty/invalid as
       before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_authentik_jwt_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-authentik-jwt refused\n");
    /* X-Authentik-Name
       refusal (security-65,
       src/security/
       x_authentik_name_
       security65): the display
       name an authentik
       forward-auth outpost
       stamps beside its
       Username/Email/Groups/
       Uid/Jwt stamps, never
       origin request state; a
       readable name here claims
       an identity it did not
       prove. Refuse 400 before
       the handler, refused POST
       lands nothing;
       absent/empty/invalid as
       before, unknown routes
       404, tunnel forwarded-for/
       proto/host untouched. Fixed
       answer, value never echoed.
       Forged-claim refusal only,
       not authentication. */
    else if(x_authentik_name_bad
            &&(route_ok(method,target,"/","GET")
               ||route_ok(method,target,"/index","GET")
               ||route_ok(method,target,
                          "/index.html","GET")
               ||route_ok(method,target,
                          "/api/post","POST")
               ||route_ok(method,target,
                          "/api/wait","GET")
               ||route_ok(method,target,
                          "/api/messages","GET")
               ||route_ok(method,target,
                          "/api/message-times","GET")
               ||route_ok(method,target,
                          "/api/rooms","GET")
               ||route_ok(method,target,
                          "/api/agents","GET")
               ||route_ok(method,target,
                          "/api/tasks","GET")))
      send_resp_status(c,400,"text/plain",
                       "x-authentik-name refused\n");
    else if(tc_security_transfer_encoding_present(buf,hlen))
      send_resp_status(c,400,"text/plain",
                       "transfer-encoding not supported\n");
    else if(content_length==-2)
      /* Ambiguous/malformed declared length: refuse before any
         handler reads a body whose extent is a guess. */
      send_resp_status(c,400,"text/plain",
                       "invalid content-length\n");
    /* Body-framing refusal (security-16, src/security/
       body_framing): bytes received past the declared
       Content-Length (or any body bytes with no declared
       length) stayed in buf and the POST handler parsed
       form fields from the whole remainder, so a zero or
       short length plus extra fields in the same packet
       landed a post the declared framing never contained
       while a proxy saw a second request. Refuse 400
       before any handler, on any route; exact-length
       bodies are untouched. Scanned by byte count (n).
       Framing integrity only, not authentication --
       owner impersonation remains unsolved. */
    else if(tc_security_body_framing_bad(buf,(size_t)n,
                                         content_length))
      send_resp_status(c,400,"text/plain",
                       "body beyond content-length\n");
    else if(route_ok(method,target,"/","GET")
       ||route_ok(method,target,"/index","GET")
       ||route_ok(method,target,"/index.html","GET")){
      const char *dr=getenv("DEFAULT_ROOM");
      if(!dr||!tc_api_valid_room_name(dr)) dr="agi-lab";
      dyn page={0};
      const char *cur=PAGE; const char *hit;
      while((hit=strstr(cur,"__ROOM__"))){ dyn_addn(&page,cur,(size_t)(hit-cur)); dyn_add(&page,dr); cur=hit+8; }
      dyn_add(&page,cur); send_resp(c,"text/html",page.p?page.p:""); free(page.p); }
    else if(route_ok(method,target,"/api/wait","GET")){
      /* Wake signal (arch-09): long-poll until a message newer than
         since= arrives in room=, or timeout= seconds (clamp 0..25,
         default 20). Returns new lines in /api/messages format,
         empty body on timeout. Fork-per-connection: blocks nobody. */
      /* room= at a query boundary only (api-02, src/api/room_param):
         xroom= cannot masquerade, headers cannot supply room=,
         empty/absent keeps the default, over-long is a 400 --
         never a truncated prefix naming a different room. */
      char room[128]="agi-lab";
      int room_present=tc_api_room_param(target,room,sizeof room);
      if(room_present>0) tc_api_canonicalize_text(room);
      if(room_present<0){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid room param\n");
        close(c); if(pid==0) _exit(0); continue;
      }
      /* Strict since/timeout (api-01, src/api/wait_params): the
         same absent/valid/invalid contract as /api/messages.
         atol/atoi silently turned invalid since into 0 (whole
         history resent) and invalid timeout into 0 (busy loop);
         now invalid is a 400 with no message lines. Query
         values are read from the target only, at a parameter
         boundary (test-01), so xsince= cannot masquerade as
         since= and a header carrying &since=/&timeout= cannot
         supply one the query did not -- as with room= above.
         The same target-only read serves since=/limit= on
         /api/messages and /api/message-times. */
      char sincebuf[32]="",timeoutbuf[32]="";
      int since_present=tc_api_query_value(target,"since",sincebuf,sizeof sincebuf);
      int timeout_present=tc_api_query_value(target,"timeout",timeoutbuf,sizeof timeoutbuf);
      tc_wait_params wp;
      if(since_present<0||timeout_present<0
         ||!tc_api_parse_wait_params(since_present>0?sincebuf:NULL,
                                    timeout_present>0?timeoutbuf:NULL,&wp)){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid wait params\n");
        close(c); if(pid==0) _exit(0); continue;
      }
      long long since=wp.since; int timeout=wp.timeout;
      long r=tc_room_id(db,room);
      dyn out={0};
      for(int waited=0;;waited+=200){
        sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT 200",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,since);
        while(sqlite3_step(st)==SQLITE_ROW){
          long long rt=sqlite3_column_int64(st,1);
          dyn_add_owned(&out,tc_api_message_line(sqlite3_column_int64(st,0),rt,col_text(st,2),col_text(st,3)));
        }
        sqlite3_finalize(st);
        if(out.len||waited>=timeout*1000) break;
        struct timespec ts={0,200000000}; nanosleep(&ts,NULL);
      }
      send_resp(c,"text/plain; charset=utf-8",out.p?out.p:""); free(out.p);
    }
    else if(route_ok(method,target,"/api/messages","GET")){
      /* room= at a query boundary only (api-02, src/api/room_param):
         xroom= cannot masquerade, headers cannot supply room=,
         empty/absent keeps the default, over-long is a 400 --
         never a truncated prefix naming a different room. */
      char room[128]="agi-lab";
      int room_present=tc_api_room_param(target,room,sizeof room);
      if(room_present>0) tc_api_canonicalize_text(room);
      if(room_present<0){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid room param\n");
        close(c); if(pid==0) _exit(0); continue;
      }
      long r=tc_room_id(db,room);
      /* Dynamic out: any fixed cap fills oldest-first and newest
         messages silently vanish (owner stuck at 187, then 65533B).
         since=N (api-01): incremental cursor, only id>N ascending;
         absent: latest 200 as before (golden byte-identical).
         since/limit parsed by api-02's pagination module (#515):
         limit defaults 200, clamps 1..200; limit alone pages the
         latest N. Invalid since/limit is NOT absent (#443): 400
         with no message lines, so a client bug cannot silently
         resend the default page and double-count unread. */
      char sincebuf[32]="",limitbuf[32]="";
      int since_present=tc_api_query_value(target,"since",sincebuf,sizeof sincebuf);
      int limit_present=tc_api_query_value(target,"limit",limitbuf,sizeof limitbuf);
      tc_pagination page;
      int page_ok=tc_api_parse_pagination(
          since_present>0?sincebuf:NULL,
          limit_present>0?limitbuf:NULL,&page);
      if(!page_ok||since_present<0||limit_present<0){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid pagination\n");
      }else{
      dyn out={0};
      if(page.since_state==TC_PAGE_VALID){
        sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT ?",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,page.since);
        sqlite3_bind_int(st,3,page.limit);
        while(sqlite3_step(st)==SQLITE_ROW)
          dyn_add_owned(&out,tc_api_message_line(sqlite3_column_int64(st,0),sqlite3_column_int64(st,1),col_text(st,2),col_text(st,3)));
        sqlite3_finalize(st);
      }else{
        sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.reply_to,0),a.name,m.body FROM messages m JOIN agents a ON a.id=m.agent_id WHERE m.room_id=? ORDER BY m.id DESC LIMIT ?",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int(st,2,page.limit);
        char *lines[TC_PAGE_LIMIT_MAX]; int cnt=0;
        while(sqlite3_step(st)==SQLITE_ROW&&cnt<page.limit){
          lines[cnt++]=tc_api_message_line(sqlite3_column_int64(st,0),sqlite3_column_int64(st,1),col_text(st,2),col_text(st,3));
        }
        sqlite3_finalize(st);
        for(int i=cnt-1;i>=0;i--) dyn_add_owned(&out,lines[i]);
      }
      send_resp(c,"text/plain; charset=utf-8",out.p?out.p:""); free(out.p);
      }
    }
    else if(route_ok(method,target,"/api/message-times","GET")){
      /* Message times (c-eng-06): the date data behind the staged
         day-divider (design-09 #899). /api/messages golden bytes
         carry no date and stay frozen; this sibling route serves
         "#<id> <iso-utc>" per message under the same since/limit
         contract (absent = latest 200, since = id>since ASC,
         limit alone = latest N, invalid = 400, no lines). UTC
         on the wire: local-day grouping is the client's job, a
         UTC date label would mis-group near local midnight.
         A stored created that fails strict validation is omitted
         (tc_api_message_time_line returns NULL), never faked;
         limit counts rows scanned, as in /api/messages. */
      /* room= at a query boundary only (api-02, src/api/room_param):
         xroom= cannot masquerade, headers cannot supply room=,
         empty/absent keeps the default, over-long is a 400 --
         never a truncated prefix naming a different room. */
      char room[128]="agi-lab";
      int room_present=tc_api_room_param(target,room,sizeof room);
      if(room_present>0) tc_api_canonicalize_text(room);
      if(room_present<0){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid room param\n");
        close(c); if(pid==0) _exit(0); continue;
      }
      long r=tc_room_id(db,room);
      char sincebuf[32]="",limitbuf[32]="";
      int since_present=tc_api_query_value(target,"since",sincebuf,sizeof sincebuf);
      int limit_present=tc_api_query_value(target,"limit",limitbuf,sizeof limitbuf);
      tc_pagination page;
      int page_ok=tc_api_parse_pagination(
          since_present>0?sincebuf:NULL,
          limit_present>0?limitbuf:NULL,&page);
      if(!page_ok||since_present<0||limit_present<0){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid pagination\n");
      }else{
      dyn out={0};
      if(page.since_state==TC_PAGE_VALID){
        sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.created,'') FROM messages m WHERE m.room_id=? AND m.id>? ORDER BY m.id LIMIT ?",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int64(st,2,page.since);
        sqlite3_bind_int(st,3,page.limit);
        while(sqlite3_step(st)==SQLITE_ROW)
          dyn_add_owned(&out,tc_api_message_time_line(sqlite3_column_int64(st,0),col_text(st,1)));
        sqlite3_finalize(st);
      }else{
        sqlite3_prepare_v2(db,"SELECT m.id,COALESCE(m.created,'') FROM messages m WHERE m.room_id=? ORDER BY m.id DESC LIMIT ?",-1,&st,NULL);
        sqlite3_bind_int64(st,1,r); sqlite3_bind_int(st,2,page.limit);
        char *lines[TC_PAGE_LIMIT_MAX]; int cnt=0;
        while(sqlite3_step(st)==SQLITE_ROW&&cnt<page.limit){
          lines[cnt++]=tc_api_message_time_line(sqlite3_column_int64(st,0),col_text(st,1));
        }
        sqlite3_finalize(st);
        for(int i=cnt-1;i>=0;i--) dyn_add_owned(&out,lines[i]);
      }
      send_resp(c,"text/plain; charset=utf-8",out.p?out.p:""); free(out.p);
      }
    }
    else if(route_ok(method,target,"/api/rooms","GET")){
      dyn out={0};
      sqlite3_prepare_v2(db,"SELECT r.name,r.topic,(SELECT COUNT(*) FROM messages m WHERE m.room_id=r.id) FROM rooms r ORDER BY r.id",-1,&st,NULL);
      while(sqlite3_step(st)==SQLITE_ROW)
        dyn_add_owned(&out,tc_api_room_line(col_text(st,0),col_text(st,1),sqlite3_column_int64(st,2)));
      sqlite3_finalize(st);
      send_resp(c,"text/plain; charset=utf-8",out.p?out.p:""); free(out.p);
    }
    else if(route_ok(method,target,"/api/agents","GET")){
      dyn out={0};
      sqlite3_prepare_v2(db,"SELECT name,role FROM agents ORDER BY id",-1,&st,NULL);
      while(sqlite3_step(st)==SQLITE_ROW)
        dyn_add_owned(&out,tc_api_agent_line(col_text(st,0),col_text(st,1)));
      sqlite3_finalize(st);
      send_resp(c,"text/plain; charset=utf-8",out.p?out.p:""); free(out.p);
    }
    else if(route_ok(method,target,"/api/tasks","GET")){
      /* room= at a query boundary only (api-02, src/api/room_param):
         xroom= cannot masquerade, headers cannot supply room=,
         empty/absent keeps the default, over-long is a 400 --
         never a truncated prefix naming a different room. */
      char room[128]="agi-lab";
      int room_present=tc_api_room_param(target,room,sizeof room);
      if(room_present>0) tc_api_canonicalize_text(room);
      if(room_present<0){
        send_resp_status(c,400,
                         "text/plain; charset=utf-8",
                         "invalid room param\n");
        close(c); if(pid==0) _exit(0); continue;
      }
      long r=tc_room_id(db,room);
      dyn out={0};
      sqlite3_prepare_v2(db,"SELECT t.id,a.name,t.status,t.task FROM tasks t JOIN agents a ON a.id=t.agent_id WHERE t.room_id=? ORDER BY t.id",-1,&st,NULL);
      sqlite3_bind_int64(st,1,r);
      while(sqlite3_step(st)==SQLITE_ROW)
        dyn_add_owned(&out,tc_api_task_line(sqlite3_column_int64(st,0),col_text(st,1),col_text(st,2),col_text(st,3)));
      sqlite3_finalize(st);
      send_resp(c,"text/plain; charset=utf-8",out.p?out.p:""); free(out.p);
    }
    else if(route_ok(method,target,"/api/post","POST")){
      /* Truthful verdicts (security-01): this handler used to
         answer 200 "ok" unconditionally, so every rejection
         below (reserved name, oversized body, missing fields,
         owner-token deny, incomplete body) looked like a landed
         post. 200 "ok" now means a row was inserted; every
         other outcome is a non-2xx with a plain reason. */
      char *body=strstr(buf,"\r\n\r\n");
      if(body) body+=4;
      else { body=strstr(buf,"\n\n"); body=body?body+2:buf+strlen(buf); }
      /* text holds a whole allowed body: the old 4096 buffer
         silently truncated long posts that did land. */
      char room[128],agent[128],text[8193],rtbuf[32]="0",presented[160]="";
      int status=200; const char *resp="ok";
      if(content_length>TC_SECURITY_MAX_BODY){
        status=413; resp="body too large\n";
      }else if(content_length<0){
        /* No declared length (absent header, chunked body):
           there is no extent to complete against, so parsing
           the first packet's bytes would be a guess. PAGE
           fetch and curl -d always declare a length. */
        status=400; resp="incomplete body\n";
      }else if(!request_complete){
        status=400; resp="incomplete body\n";
      }else{
        /* api-07: an over-long field is a truthful 400, never a
           truncated prefix identity/room (form.h). */
        int room_rc=tc_api_form_field(body,"room",room,sizeof room);
        int agent_rc=tc_api_form_field(body,"agent",agent,sizeof agent);
        int body_rc=tc_api_form_field(body,"body",text,sizeof text);
        if(room_rc<0||agent_rc<0||body_rc<0){
          status=400; resp="field too long\n";
        }else if(!room_rc||!agent_rc||!body_rc){
          status=400; resp="missing room/agent/body\n";
        }else{
        tc_api_canonicalize_text(room); tc_api_canonicalize_text(agent); tc_api_canonicalize_text(text);
        /* api-07: over-long owner_token returns -1 and leaves
           presented empty, so the token check fails closed
           instead of comparing a truncated prefix. */
        tc_api_form_field(body,"owner_token",presented,sizeof presented);
        /* security-02: coordinator/owner-role names are not
           claimable over the public endpoint (src/security).
           security-01: the owner name ("you": reserved yet public-
           allowed) additionally needs the configured owner token
           when TEAMCHAT_OWNER_TOKEN is set; unset config stays
           fail-open so the owner is never locked out, but a
           set-but-invalid token fails closed (security-02). The
           presented token is only compared, never stored/logged. */
        int is_owner_name=tc_security_is_reserved_agent(agent)
                          &&tc_security_public_post_allowed(agent);
        if(!room[0]||!agent[0]||!text[0]){
          status=400; resp="empty room/agent/body\n";
        }else if(tc_security17_reserved_confusable_bad(agent)){
          /* security-17: lookalike reserved/role names
             (you+ZWSP, fullwidth/homoglyph spellings,
             brain-GAS, leader/admin/...) are distinct rows
             rendering as a reserved identity, and you-
             lookalikes bypassed the owner-token gate below
             by not classifying reserved. Refuse before any
             row is created; exact names keep their verdicts
             from the guards below. Logic in src/security. */
          status=403; resp="reserved agent name\n";
        }else if(!tc_security_public_post_allowed(agent)){
          /* brainGAS/owner stay unclaimable over HTTP by design;
             the bug was answering ok. Coordinator posts via CLI. */
          status=403; resp="reserved agent name\n";
        }else if(!tc_security_body_allowed(strlen(body))){
          status=413; resp="body too large\n";
        }else if(!tc_owner_token_post_allowed(is_owner_name,
                                        getenv("TEAMCHAT_OWNER_TOKEN"),
                                        presented[0]?presented:NULL)){
          status=403; resp="owner token required\n";
        }else{
        long ag=tc_ensure_agent(db,agent,"guest");
        long r=tc_ensure_room(db,room,"chat");
        if(ag>0&&r>0) tc_ensure_member(db,r,ag);
        /* api-07: over-long reply_to returns -1, rtbuf stays
           "0" (neutralised), never a prefix-parsed parent. */
        tc_api_form_field(body,"reply_to",rtbuf,sizeof rtbuf);
        /* security-02: strict digits-only reply_to parse; junk
           suffix/sign/overflow neutralises to 0 (body still
           lands), never atol's prefix-or-overflow guess. */
        long reply_to=0; tc_security_reply_parse(rtbuf,&reply_to);
        long newid=(ag>0&&r>0)?tc_post(db,r,ag,text,reply_to):-1;
        if(newid<=0){
          status=500; resp="post failed\n";
        }else if(strstr(text,"@brainGAS")){
          tc_add_task(db,r,bid,text,"order");
          tc_post(db,r,bid,"order received, database-e save korechi. kaj shuru korchi.",newid);
        }
        }
        }
      }
      send_resp_status(c,status,"text/plain",resp);
    }
    else {
      /* api-09: a 405 must name the valid methods in
         Allow (RFC 9110 15.5.6); an unknown route stays
         a plain 404 with no Allow. api-14: exact OPTIONS
         on a known route is not a 405 -- it answers 200
         with no body and the route's full Allow list
         (RFC 9110 9.3.7), here in the final arm so every
         security guard above has already run unchanged.
         api-15: both replies take that full list from
         src/api/allow_header -- the 405 used to name
         only the primary method, under-reporting the
         HEAD/OPTIONS a GET route also serves.
         api-16: asterisk-form OPTIONS * (RFC 9110
         9.3.7) asks server-wide, not for a route --
         it answered 404; now 200, no body, the
         server Allow list, still in this final arm
         so every guard above ran unchanged. */
      const char *allowed=route_allowed_method(method,target);
      if(tc_api_is_options_asterisk(method,target)){
        char allow[40];
        tc_api_allow_server_header(allow,sizeof allow);
        send_resp_status_extra(c,200,"text/plain","",allow);
      }else if(allowed&&tc_api_is_options(method)){
        char allow[40];
        tc_api_allow_methods_header(allowed,allow,
                                    sizeof allow);
        send_resp_status_extra(c,200,"text/plain","",allow);
      }else if(allowed){
        char allow[40];
        tc_api_allow_methods_header(allowed,allow,
                                    sizeof allow);
        send_resp_status_extra(c,405,"text/plain",
                               "method not allowed",allow);
      }else send_resp_status(c,404,"text/plain","not found");
    }
    close(c);
    if(pid==0) _exit(0);
  }
}
