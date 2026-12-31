#!/usr/bin/env python3
"""arch-17: component-size ratchet guard for the UI/design
component files (src/ui/**/*.js, src/ui/**/*.css,
src/design/**/*.css, src/design/**/*.js).

arch-14 budgets the two entry TUs, arch-15 every src/**/*.c
module and arch-16 every header, but none of them budgets
the component layer: the 66 pure-renderer JS components and
token-only CSS files that carry the page's behaviour and
look. A component can accrete rule by rule / branch by
branch into a god-component -- the single-file shape the
organised library/module split exists to prevent, rebuilt
in the presentation layer -- while every existing guard
stays green. Today the largest are message-body.css (190
lines) and task-panel.js (137); the rest sit well under
that precisely because each owns one component concern.

The contract, machine-checked over exactly that file set:

* each component stays at or under a pinned line budget
  AND a pinned byte budget (bytes close the long-line /
  minified stuffing evasion: rules hidden in one giant
  line still count);
* budgets are a ratchet, not a target: when a component
  shrinks well below its budget the guard fails until the
  budget is tightened in the same push, so headroom cannot
  quietly accumulate and then be spent on accretion;
* a new component file with no budget entry fails, and a
  budgeted component that disappears fails, so the budget
  table always names exactly the component set (arch-06
  already forces run.sh wiring for tests; this forces the
  size decision for a new component);
* raising a budget is allowed only as a deliberate, named
  act: edit BUDGETS here and say why in the commit, in the
  same push that grows that component. Growing a component
  for its own concern (its own states/rules) is the
  expected reason; a second concern belongs in a new
  component file, not in a raised budget. On a rebase over
  a peer push that grew a component, re-pin to the true
  merged size and name whose growth it is -- never loosen
  silently to get green.

Scope limit, named: this pins size only. What a component
may contain (tokens only, no raw hex/emoji, pure renderers)
stays with the per-component design/ui guard tests; C
implementation/header size stays arch-14/15/16. The PAGE
literal inside teamserver.c is an entry concern (arch-14),
not a component file.

Synthetic negative controls run first, so a broken checker
cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

PATTERNS = (
    "src/ui/**/*.js",
    "src/ui/**/*.css",
    "src/design/**/*.css",
    "src/design/**/*.js",
)

# component -> (line budget, byte budget). Budgets are
# pinned at the sizes on main when this guard landed
# (652aae7, api-14 OPTIONS, on top of arch-16 which left
# the component layer as the unbudgeted surface; rebased
# over design-21 2058c5c, whose forced-colors badge shape
# cue grew src/design/badge.css 51/1925 -> 68/2494,
# re-pinned to the true merged size; ui-15 9a482d9 added
# src/ui/components/room-pick.js 59/2143, budgeted at its
# landed size; ui-16 added
# src/ui/components/composer-presence.js 49/1846,
# budgeted at its landed size).
# design-22 added src/design/proof-main.css 186/5644
# (premium main-screen proof piece, owner #1566,
# rebased over ui-16 composer-presence budget) and
# grew tokens.css 83/3071 -> 86/3246 for its three
# tokens (radius-lg/font-xl/shadow-card), re-pinned
# named-act in the same push.
# design-23 grew src/design/proof-main.css 186/5644
# -> 193/6036 for the message-body spacing refinement
# + comment (proof piece only, owner #1566 gate).
# ui-17 added src/ui/components/jump-latest-key-ui17.js
# 34/1360, budgeted at its landed size.
# design-24 grew src/design/proof-main.css for the
# message-card focus-within ring + comment (proof
# piece only, owner #1566 premium verdict gate).
# ui-18 added src/ui/components/message-time-ui18.js
# 36/1416, budgeted at its landed size.
# ui-19 added src/ui/components/
# mention-highlight-ui19.js 45/1761, budgeted
# at its landed size.
# ui-20 added src/ui/components/
# relative-time-ui20.js 44/1819, budgeted
# at its landed size.
# ui-21 added src/ui/components/
# quote-label-ui21.js 41/1530, budgeted
# at its landed size.
# ui-22 added src/ui/components/
# reply-title-ui22.js 36/1329, budgeted
# at its landed size.
# ui-23 added src/ui/components/
# room-title-ui23.js 40/1475, budgeted
# at its landed size.
# ui-24 added src/ui/components/
# agent-title-ui24.js 39/1385, budgeted
# at its landed size.
# ui-25 added src/ui/components/
# task-title-ui25.js 42/1494, budgeted
# at its landed size.
# ui-26 added src/ui/components/
# message-agent-title-ui26.js 42/1521,
# budgeted at its landed size.
# ui-27 added src/ui/components/
# room-header-title-ui27.js 35/1193,
# budgeted at its landed size.
# ui-28 added src/ui/components/
# room-count-title-ui28.js 35/1219,
# budgeted at its landed size.
# ui-29 added src/ui/components/
# agent-count-title-ui29.js 35/1195,
# budgeted at its landed size.
# ui-30 added src/ui/components/
# task-count-title-ui30.js 41/1365,
# budgeted at its landed size.
# ui-31 added src/ui/components/
# agent-name-title-ui31.js 39/1270,
# budgeted at its landed size.
# ui-32 added src/ui/components/
# owner-token-title-ui32.js 41/1290,
# budgeted at its landed size.
# ui-33 added src/ui/components/
# message-draft-title-ui33.js 40/1295,
# budgeted at its landed size.
# db-34 re-pin added src/ui/components/send-button-title-ui34.js
# (42/1374): ui-34 component landed
# without a size budget and blocked CI
# for every later push.
# ui-35 added src/ui/components/
# cancel-reply-title-ui35.js
# 38/1214, budgeted at its
# landed size.
# ui-36 added src/ui/components/
# new-messages-pill-title-ui36.js
# 40/1298, budgeted
# at its landed size.
# ui-37 added src/ui/components/
# retry-load-title-ui37.js
# 38/1150, budgeted
# at its landed size.
# ui-38 added src/ui/components/
# composer-count-title-ui38.js
# 41/1287, budgeted at its
# landed size.
# ui-39 added src/ui/components/
# order-card-title-ui39.js
# 37/1097, budgeted at its
# landed size.
# ui-40 added src/ui/components/
# day-divider-title-ui40.js
# 33/998, budgeted at its
# landed size.
# ui-41 added src/ui/components/
# order-badge-title-ui41.js
# 34/996, budgeted at its
# landed size.
# ui-42 added src/ui/components/
# order-room-title-ui42.js
# 36/1035, budgeted at its
# landed size.
# ui-43 added src/ui/components/
# order-agent-title-ui43.js
# 37/1079, budgeted at its
# landed size.
# ui-44 added src/ui/components/
# task-section-count-title-
# ui44.js 42/1360, budgeted at
# its landed size.
# ui-45 added src/ui/components/
# message-id-title-ui45.js
# 35/1031, budgeted at its
# landed size.
# ui-46 added src/ui/components/
# task-status-title-ui46.js
# 33/989, budgeted at its
# landed size.
# ui-47 added src/ui/components/
# task-agent-title-ui47.js
# 34/1002, budgeted at its
# landed size.
# ui-48 added src/ui/components/
# agent-role-title-ui48.js
# 34/1016, budgeted at its
# landed size.
# ui-49 added src/ui/components/
# agent-row-name-title-ui49.js
# 35/1056, budgeted at its
# landed size.
# ui-50 added src/ui/components/
# reply-bar-agent-title-ui50.js
# 35/1057, budgeted at its
# landed size.
# ui-51 added src/ui/components/
# reply-bar-quote-title-ui51.js
# 33/1002, budgeted at its
# landed size.
# ui-52 added src/ui/components/
# reply-bar-label-title-ui52.js
# 33/1013, budgeted at its
# landed size.
# ui-53 added src/ui/components/
# order-card-text-title-ui53.js
# 34/1043, budgeted at its
# landed size.
# ui-54 added src/ui/components/
# task-text-title-ui54.js
# 33/986, budgeted at its
# landed size.
# ui-55 added src/ui/components/
# task-section-heading-title-ui55.js
# 34/1088, budgeted at its
# landed size.
# ui-56 added src/ui/components/
# task-panel-empty-title-ui56.js
# 33/1031, budgeted at its
# landed size.
# ui-57 added src/ui/components/
# order-card-label-title-ui57.js
# 33/1037, budgeted at its
# landed size.
# ui-58 added src/ui/components/
# order-badge-label-title-ui58.js
# 34/1061, budgeted at its
# landed size.
# ui-59 added src/ui/components/
# day-divider-label-title-ui59.js
# 35/1055, budgeted at its
# landed size.
# ui-60 added src/ui/components/
# quote-agent-title-ui60.js
# 36/1029, budgeted at its
# landed size.
# ui-61 added src/ui/components/
# quote-body-title-ui61.js
# 38/1061, budgeted at its
# landed size.
# ui-62 added src/ui/components/
# quote-id-title-ui62.js
# 39/1102, budgeted at its
# landed size.
# ui-63 added src/ui/components/
# mention-title-ui63.js
# 39/1094, budgeted at its
# landed size.
# ui-64 added src/ui/components/
# room-topic-title-ui64.js
# 36/1023, budgeted at its
# landed size.
# ui-65 added src/ui/components/
# room-name-title-ui65.js
# 36/1008, budgeted at its
# landed size.
# ui-66 added src/ui/components/
# new-messages-pill-count-
# title-ui66.js 36/1164,
# budgeted at its landed size.
# ui-67 added src/ui/components/
# new-messages-pill-label-
# title-ui67.js 39/1278,
# budgeted at its landed size.
# ui-68 added src/ui/components/
# message-body-title-ui68.js
# 37/1063, budgeted at its
# landed size.
# ui-69 added src/ui/components/
# room-row-main-title-ui69.js
# 39/1155, budgeted at
# its landed size.
# ui-70 added src/ui/components/
# message-head-title-ui70.js
# 45/1378, budgeted at
# its landed size.
# ui-72 added src/ui/components/
# order-card-meta-title-ui72.js
# 44/1309, budgeted at
# its landed size.
# ui-73 added src/ui/components/
# order-card-head-title-ui73.js
# 43/1311, budgeted at
# its landed size.
# ui-76 added src/ui/components/
# task-panel-head-title-ui76.js
# 46/1501, budgeted at
# its landed size.
# ui-77 added src/ui/components/
# room-list-head-title-ui77.js
# 42/1316, budgeted at
# its landed size.
# ui-79 added src/ui/components/
# task-panel-section-title-ui79.js
# 47/1531, budgeted at
# its landed size.
# ui-81 added src/ui/components/
# task-panel-list-title-ui81.js
# 47/1523, budgeted at
# its landed size.
# ui-82 added src/ui/components/
# room-list-items-title-ui82.js
# 42/1320, budgeted at
# its landed size.
# ui-83 added src/ui/components/
# room-list-title-ui83.js
# 43/1309, budgeted at
# its landed size.
# ui-84 added src/ui/components/
# room-list-section-title-ui84.js
# 43/1358, budgeted at
# its landed size.
# ui-85 added src/ui/components/
# agent-list-title-ui85.js
# 43/1326, budgeted at
# its landed size.
# ui-86 added src/ui/components/
# composer-meta-title-ui86.js
# 40/1197, budgeted at
# its landed size.
# ui-87 added src/ui/components/
# task-panel-title-ui87.js
# 46/1351, budgeted at
# its landed size.
# ui-90 added src/ui/components/
# app-header-identity-title-
# ui90.js
# 45/1448, budgeted at
# its landed size.
# ui-91 added src/ui/components/
# app-header-brand-title-
# ui91.js
# 42/1201, budgeted at
# its landed size.
# ui-93 added src/ui/components/
# app-header-subtitle-title-
# ui93.js
# 42/1226, budgeted at
# its landed size.
# ui-104 added src/ui/components/
# app-header-title-ui104.js
# 43/1234, budgeted at
# its landed size.
# ui-106 added src/ui/components/
# app-main-title-ui106.js
# 45/1256, budgeted at
# its landed size.
# Raising any entry needs a named reason in the same commit.
BUDGETS = {
    "src/design/accessibility.css": (60, 1417),
    "src/ui/components/send-button-title-ui34.js": (42, 1374),
    "src/ui/components/cancel-reply-title-ui35.js": (38, 1214),
    "src/ui/components/new-messages-pill-title-ui36.js": (40, 1298),
    "src/ui/components/retry-load-title-ui37.js": (38, 1150),
    "src/ui/components/composer-count-title-ui38.js": (41, 1287),
    "src/ui/components/order-card-title-ui39.js": (37, 1097),
    "src/ui/components/day-divider-title-ui40.js": (33, 998),
    "src/ui/components/order-badge-title-ui41.js": (34, 996),
    "src/ui/components/order-room-title-ui42.js": (36, 1035),
    "src/ui/components/order-agent-title-ui43.js": (37, 1079),
    "src/ui/components/task-section-count-title-ui44.js": (42, 1360),
    "src/ui/components/message-id-title-ui45.js": (35, 1031),
    "src/ui/components/task-status-title-ui46.js": (33, 989),
    "src/ui/components/task-agent-title-ui47.js": (34, 1002),
    "src/ui/components/agent-role-title-ui48.js": (34, 1016),
    "src/ui/components/agent-row-name-title-ui49.js": (35, 1056),
    "src/ui/components/reply-bar-agent-title-ui50.js": (35, 1057),
    "src/ui/components/reply-bar-quote-title-ui51.js": (33, 1002),
    "src/ui/components/reply-bar-label-title-ui52.js": (33, 1013),
    "src/ui/components/order-card-text-title-ui53.js": (34, 1043),
    "src/ui/components/task-text-title-ui54.js": (33, 986),
    "src/ui/components/task-section-heading-title-ui55.js": (34, 1088),
    "src/ui/components/task-panel-empty-title-ui56.js": (33, 1031),
    "src/ui/components/order-card-label-title-ui57.js": (33, 1037),
    "src/ui/components/order-badge-label-title-ui58.js": (34, 1061),
    "src/ui/components/day-divider-label-title-ui59.js": (35, 1055),
    "src/ui/components/quote-agent-title-ui60.js": (36, 1029),
    "src/ui/components/quote-body-title-ui61.js": (38, 1061),
    "src/ui/components/quote-id-title-ui62.js": (39, 1102),
    "src/ui/components/mention-title-ui63.js": (39, 1094),
    "src/ui/components/room-topic-title-ui64.js": (36, 1023),
    "src/ui/components/room-name-title-ui65.js": (36, 1008),
    "src/ui/components/new-messages-pill-count-title-ui66.js": (36, 1164),
    "src/ui/components/new-messages-pill-label-title-ui67.js": (39, 1278),
    "src/ui/components/message-body-title-ui68.js": (37, 1063),
    "src/ui/components/room-row-main-title-ui69.js": (39, 1155),
    "src/ui/components/message-head-title-ui70.js": (45, 1378),
    "src/ui/components/order-card-meta-title-ui72.js": (44, 1309),
    "src/ui/components/order-card-head-title-ui73.js": (43, 1311),
    "src/ui/components/task-panel-head-title-ui76.js": (46, 1501),
    "src/ui/components/room-list-head-title-ui77.js": (42, 1316),
    "src/ui/components/task-panel-section-title-ui79.js": (47, 1531),
    "src/ui/components/task-panel-list-title-ui81.js": (47, 1523),
    "src/ui/components/room-list-items-title-ui82.js": (42, 1320),
    "src/ui/components/room-list-title-ui83.js": (43, 1309),
    "src/ui/components/room-list-section-title-ui84.js": (43, 1358),
    "src/ui/components/agent-list-title-ui85.js": (43, 1326),
    "src/ui/components/composer-meta-title-ui86.js": (40, 1197),
    "src/ui/components/task-panel-title-ui87.js": (46, 1351),
    "src/ui/components/app-header-identity-title-ui90.js": (45, 1448),
    "src/ui/components/app-header-brand-title-ui91.js": (42, 1201),
    "src/ui/components/app-header-subtitle-title-ui93.js": (42, 1226),
    "src/ui/components/app-header-title-ui104.js": (43, 1234),
    "src/ui/components/app-main-title-ui106.js": (45, 1256),
    "src/design/agent-row.css": (141, 4550),
    "src/design/app-header.css": (110, 3037),
    "src/design/autofill.css": (38, 1515),
    "src/design/badge.css": (68, 2494),
    "src/design/composer-focus.css": (35, 1345),
    "src/design/composer-reply.css": (102, 3285),
    "src/design/composer.css": (149, 3831),
    "src/design/contrast.css": (30, 1056),
    "src/design/day-divider.css": (91, 2662),
    "src/design/design03-visual-audit.css": (100, 3493),
    "src/design/design04-message-list.css": (150, 5236),
    "src/design/design04-mobile.css": (144, 5591),
    "src/design/design10-skeleton.css": (38, 1430),
    "src/design/empty-state.css": (141, 3871),
    "src/design/empty-state.js": (68, 4203),
    "src/design/focus-scroll.css": (20, 908),
    "src/design/layout.css": (43, 1532),
    "src/design/message-actions.css": (130, 3701),
    "src/design/message-body.css": (190, 5251),
    "src/design/message-meta.css": (89, 2522),
    "src/design/mobile.css": (93, 2966),
    "src/design/native-controls.css": (31, 1229),
    "src/design/new-messages-pill.css": (96, 2963),
    "src/design/order-card.css": (166, 4604),
    "src/design/print.css": (108, 2448),
    "src/design/proof-main.css": (206, 6583),
    "src/design/reduced-transparency.css": (37, 1585),
    "src/design/reply-context.css": (119, 3256),
    "src/design/room-header.css": (125, 3670),
    "src/design/room-list.css": (138, 3892),
    "src/design/room-row.css": (29, 1553),
    "src/design/safe-area.css": (30, 1320),
    "src/design/scroll-chain.css": (21, 957),
    "src/design/scrollbar.css": (45, 1454),
    "src/design/selection.css": (32, 1000),
    "src/design/task-panel.css": (150, 4189),
    "src/design/task-row.css": (95, 2790),
    "src/design/text-wrap.css": (20, 843),
    "src/design/tokens.css": (86, 3246),
    "src/design/touch.css": (30, 1071),
    "src/design/viewport.css": (27, 939),
    "src/design/visual.css": (74, 2403),
    "src/ui/components/agent-row.js": (45, 2193),
    "src/ui/components/chat-message.js": (53, 2562),
    "src/ui/components/composer-draft.js": (59, 2384),
    "src/ui/components/composer-presence.js": (49, 1846),
    "src/ui/components/composer.js": (56, 2321),
    "src/ui/components/enter-send.js": (39, 1576),
    "src/ui/components/jump-latest-key-ui17.js": (34, 1360),
    "src/ui/components/keyboard-shortcuts.js": (46, 1887),
    "src/ui/components/load-settle.js": (71, 2865),
    "src/ui/components/message-time-ui18.js": (36, 1416),
    "src/ui/components/mention-highlight-ui19.js": (45, 1761),
    "src/ui/components/relative-time-ui20.js": (44, 1819),
    "src/ui/components/quote-label-ui21.js": (41, 1530),
    "src/ui/components/reply-title-ui22.js": (36, 1329),
    "src/ui/components/room-title-ui23.js": (40, 1475),
    "src/ui/components/agent-title-ui24.js": (39, 1385),
    "src/ui/components/task-title-ui25.js": (42, 1494),
    "src/ui/components/message-agent-title-ui26.js": (42, 1521),
    "src/ui/components/room-header-title-ui27.js": (35, 1193),
    "src/ui/components/room-count-title-ui28.js": (35, 1219),
    "src/ui/components/agent-count-title-ui29.js": (35, 1195),
    "src/ui/components/task-count-title-ui30.js": (41, 1365),
    "src/ui/components/agent-name-title-ui31.js": (39, 1270),
    "src/ui/components/owner-token-title-ui32.js": (41, 1290),
    "src/ui/components/message-draft-title-ui33.js": (40, 1295),
    "src/ui/components/log-refresh.js": (38, 1699),
    "src/ui/components/message-list.js": (128, 4258),
    "src/ui/components/new-messages-pill.js": (65, 2525),
    "src/ui/components/order-card.js": (59, 2656),
    "src/ui/components/panel-refresh.js": (40, 1783),
    "src/ui/components/reply-bar.js": (37, 1822),
    "src/ui/components/room-pick.js": (59, 2143),
    "src/ui/components/room-row.js": (44, 1950),
    "src/ui/components/send-guard.js": (55, 2174),
    "src/ui/components/send-result.js": (68, 2428),
    "src/ui/components/send-settle.js": (61, 2541),
    "src/ui/components/status-badge.js": (44, 2298),
    "src/ui/components/task-line.js": (40, 1722),
    "src/ui/components/task-panel.js": (137, 4933),
    "src/ui/components/task-row.js": (27, 1306),
    "src/ui/components/title-badge.js": (54, 1959),
    "src/ui/components/unseen-visibility.js": (70, 2718),
}

# How far a component may shrink below budget before the
# budget must be tightened in the same push (the ratchet
# tooth). Slightly looser than arch-16's header slack:
# components are larger, a CSS rule block or a renderer
# branch is several lines at once.
LINE_SLACK = 8
BYTE_SLACK = 512

# Floor below today's 66 components, so a collapsed glob
# cannot pass vacuously even if the budget table were
# gutted with it.
MIN_COMPONENTS = 60


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(components, budgets, min_components=0):
    """components: {path: bytes}; budgets as BUDGETS.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(components) < min_components:
        problems.append(
            "only %d components found (floor %d); glob or "
            "tree collapsed" % (len(components), min_components)
        )
    for path in sorted(set(components) - set(budgets)):
        problems.append(
            "%s: new component with no size budget -- add a "
            "BUDGETS entry in "
            "tests/arch17_component_size_ratchet_guard.py in "
            "this push, sized to its one concern" % path
        )
    for path in sorted(set(budgets) - set(components)):
        problems.append(
            "%s: budgeted component missing -- remove its "
            "BUDGETS entry in this push if the component "
            "is gone" % path
        )
    for path in sorted(set(components) & set(budgets)):
        line_budget, byte_budget = budgets[path]
        data = components[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty component" % path)
            continue
        if lines > line_budget:
            problems.append(
                "%s: %d lines over budget %d -- split the "
                "new concern into its own component file, or "
                "raise the budget in "
                "tests/arch17_component_size_ratchet_guard.py "
                "with a named reason in this commit"
                % (path, lines, line_budget)
            )
        if nbytes > byte_budget:
            problems.append(
                "%s: %d bytes over budget %d -- split the "
                "new concern into its own component file, or "
                "raise the budget in "
                "tests/arch17_component_size_ratchet_guard.py "
                "with a named reason in this commit"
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
    budgets = {
        "src/design/a.css": (10, 100),
        "src/ui/components/b.js": (10, 100),
    }
    good_a = b"x\n" * 10
    good = {"src/design/a.css": good_a,
            "src/ui/components/b.js": good_a}
    cases = [
        ("positive", good, budgets, 0, False),
        ("over line budget",
         {"src/design/a.css": good_a + b"y\n",
          "src/ui/components/b.js": good_a},
         budgets, 0, True),
        ("over byte budget (minified stuffing)",
         {"src/design/a.css": b"z" * 200 + b"\n" + b"x\n" * 9,
          "src/ui/components/b.js": good_a},
         budgets, 0, True),
        ("new component without budget",
         {"src/design/a.css": good_a,
          "src/ui/components/b.js": good_a,
          "src/design/c.css": good_a},
         budgets, 0, True),
        ("budgeted component missing",
         {"src/design/a.css": good_a},
         budgets, 0, True),
        ("empty component",
         {"src/design/a.css": b"",
          "src/ui/components/b.js": good_a},
         budgets, 0, True),
        ("stale budget slack (ratchet tooth)",
         good,
         {"src/design/a.css": (100, 10000),
          "src/ui/components/b.js": (10, 100)},
         0, True),
        ("component floor",
         good, budgets, 99, True),
    ]
    failures = []
    for name, components, case_budgets, floor, expect in cases:
        problems = check(components, case_budgets, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s" % (name, problems)
            )
    return failures


def main():
    failures = synthetic_controls()
    components = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                components[path.relative_to(ROOT).as_posix()] = \
                    path.read_bytes()
    failures.extend(check(components, BUDGETS, MIN_COMPONENTS))
    if failures:
        for failure in failures:
            print("arch17-component-size-ratchet FAIL: %s" % failure)
        return 1
    largest = max(components, key=lambda p: line_count(components[p]))
    print("arch17-component-size-ratchet-ok (%d components, "
          "largest %s %d/%d lines)"
          % (len(components), largest,
             line_count(components[largest]),
             BUDGETS[largest][0]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
