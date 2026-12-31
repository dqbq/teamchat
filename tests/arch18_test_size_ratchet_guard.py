#!/usr/bin/env python3
"""arch-18: test-size ratchet guard for tests/*.{py,c,js}.

arch-14 budgets the two entry TUs, arch-15 every src/**/*.c
module, arch-16 every header and arch-17 every UI/design
component, but none of them budgets the test suite itself.
A test file can accrete scenario by scenario into a
god-test -- the single-file shape the organised
library/module split exists to prevent, rebuilt in the
suite that is supposed to police it -- while every
existing guard stays green. Measured on main 66e37ef:
216 test files, median 98 lines, p90 149, yet 13 files
sit over 200 lines, up to tests/header_test.c at 735.

The contract, machine-checked over exactly that file set:

* every test file stays at or under a global cap of 200
  lines AND 9000 bytes (bytes close the long-line /
  minified stuffing evasion), just above today's largest
  unpinned files (security01_post_landing.py, 195 lines;
  page_new_messages_pill.test.js, 8304 bytes);
* the files already over the cap are grandfathered at
  their exact landed size in PINNED below -- pinned, not
  exempt: growing past the pin fails, and shrinking well
  below it fails until the pin is tightened in the same
  push, so headroom cannot quietly accumulate and then be
  spent on accretion (the ratchet tooth);
* a new test file over the cap fails unless it is pinned
  here with a named reason in the same commit; splitting
  the new scenario into its own test file is the expected
  answer, a pin is the deliberate exception;
* a pinned file that disappears fails, so PINNED always
  names exactly the over-cap set; when a pinned file
  shrinks to under the cap, remove its pin in that push.

This guard itself exceeds the cap (synthetic controls +
the pin table), so it self-pins at its landed size in
PINNED, named like the rest -- no silent self-exemption.

Scope limit, named: this pins size only. What a test
asserts stays with the test; tests/golden/*.txt fixtures
(largest 15 lines) are data, not code, and are excluded;
run.sh wiring for every test stays arch-06. On a rebase
over a peer push that grew a test file, re-pin to the
true merged size and name whose growth it is -- never
loosen silently to get green.

Synthetic negative controls run first, so a broken
checker cannot pass vacuously.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

PATTERNS = ("tests/*.py", "tests/*.c", "tests/*.js")

LINE_CAP = 200
BYTE_CAP = 9000

# test file -> (line pin, byte pin), exact sizes on main
# db-34 raised arch14/15/16/17 pins:
# encoding-guard + api-34/ui-34 re-pin
# comments/entries grew those guard files.
# 66e37ef when this guard landed. Raising any entry needs
# a named reason in the same commit. Rebased over
# api-16 76a1c62, whose budget re-pins grew arch14
# 224/9085 -> 227/9209, arch15 261/10319 ->
# 265/10533, arch16 267/10495 -> 271/10690;
# re-pinned to the true merged sizes; then over
# db-16 5581aa9, arch15 -> 267/10649 and arch16
# -> 273/10804, re-pinned likewise; ui-16 (rebased
# over arch-18) grew arch14 -> 232/9451 and arch17
# -> 308/12312 for its composer-presence budget
# entries, re-pinned to the true merged sizes;
# security-16 (rebased over arch-18/ui-16) grew
# arch15 -> 272/10855 and arch16 -> 277/10989 with
# its budget pins + provenance comments, and arch14
# past ui-16's pin with its own, all re-pinned to
# the true merged sizes below; its new tests sit
# under the cap, unpinned.
# design-22 (rebased over api-16/db-16/arch-18/
# ui-16/security-16) grew arch14 and arch17 for
# its proof-piece budget entries and this guard
# for this note; re-pinned to true merged sizes.
# design-23 grew arch14/arch17 for its proof-piece
# spacing budget entries and this guard for this
# note; re-pinned to the true merged sizes below.
# ui-17 (rebased over design-23) grew arch14/arch17
# for its jump-latest-key
# budget entries and this guard for this note,
# re-pinned to true merged sizes likewise.
# security-17 grew arch14/15/16 with its budget pins
# + provenance comments, re-pinned to the true merged
# sizes below; its new tests sit under the cap.
# re-pinned to true merged sizes likewise; ui-17
# fix round re-pinned arch15/arch16 to true sizes
# after api-17 growth (its CI was cancelled).
# design-24 grew arch14/arch17 for its proof-piece
# focus-within budget entries and this guard for
# this note; re-pinned to the true merged sizes.
# ui-18 grew arch14/arch17 for its message-time
# budget entries and this guard for this note,
# re-pinned to true merged sizes likewise.
# db-18 (rebased over design-24/ui-18) grew arch14/15/16
# with its trigger-guard budget pins + provenance comments,
# re-pinned to the true merged sizes below; its new tests
# sit under the cap.
# security-18 grew arch14/15/16 with its budget pins
# + provenance comments, re-pinned to the true merged
# sizes below; its new tests sit under the cap.
# api-18 (rebased over security-18) grew
# arch14/15/16 with its budget pins + provenance
# comments, re-pinned below; its new tests sit
# under the cap.
# security-19 grew arch14/15/16 with its budget
# pins + provenance comments, re-pinned below; its
# new tests sit under the cap.
# ui-19 (rebased over security-19) grew arch14/17
# with its budget pins + provenance comments,
# re-pinned below; its new test sits under cap.
# db-19 grew arch14/15/16 with its extra-index budget
# pins + provenance comments, re-pinned below; its new
# tests sit under the cap.
# api-19 grew arch14/15/16 likewise, re-pinned
# below; its new tests sit under the cap.
# db-20 grew arch14/15/16 with its view-guard budget
# pins + provenance comments, re-pinned below; its new
# tests sit under the cap.
# ui-20 (rebased over db-20) grew arch14/17 with its
# relative-time budget pins + provenance comments,
# re-pinned below; its new test sits under cap.
# security-20 grew arch14/15/16 likewise, re-pinned
# below; its new tests sit under the cap.
# api-20 grew arch14/15/16/20 likewise, re-pinned
# below; its new tests sit under the cap.
# api-20 also pins arch20 below: its named-raise
# provenance took it to 203 lines, over the cap.
# ui-21 grew arch14/17/20 with its quote-label
# budget pins + provenance comments, re-pinned
# below; its new test sits under the cap.
# arch-23 (rebased over ui-21) grew arch20 likewise,
# re-pinned below; its new guard sits under cap.
# security-21 grew arch14/15/16/20 likewise,
# re-pinned below; its new tests sit under cap.
# ui-22 grew arch14/17/20 with its reply-title
# budget pins + provenance comments, re-pinned
# below; its new test sits under the cap.
# arch-24 (rebased over design-28/security-22/
# ui-22) grew arch20 likewise, re-pinned below;
# its new guard sits under cap.
# db-22 (rebased over arch-24) grew arch14/15/16/20
# likewise, re-pinned to true merged sizes below;
# its new tests sit under cap.
# api-22 (rebased over design-28/security-22/
# ui-22/arch-24/db-22) grew arch14/15/16/20
# likewise, re-pinned to true merged sizes
# below; its new tests sit under cap.
# ui-23 grew arch14/17/20 with its room-title
# budget pins + provenance comments, re-pinned
# below; its new test sits under the cap.
# api-23 (rebased over design-29/ui-23) grew
# arch14/15/16/20 likewise, re-pinned to true
# merged sizes below; its new tests sit under
# cap.
# security-23 grew arch14/15/16/20 likewise,
# re-pinned to true merged sizes below; its
# new tests sit under cap.
# arch-25 (rebased over design-29/ui-23/api-23/
# security-23) grew arch20 likewise, re-pinned
# below; its new guard sits under cap.
# db-23 (rebased over design-29/ui-23/api-23)
# grew arch14/15/16/20 likewise, re-pinned
# to true merged sizes below; its new tests sit
# under cap.
# ui-24 grew arch14/17/20 with its agent-title
# budget pins + provenance comments, re-pinned
# below; its new test sits under the cap.
# api-24 grew arch14/15/16/20 likewise,
# re-pinned to true merged sizes below; its
# new tests sit under cap.
# arch-26 (rebased over security-24/design-30/
# ui-24/api-24) grew arch15/16/20 likewise,
# re-pinned below; its new guard sits under cap.
# db-24 grew arch14/15/16/20 likewise, re-pinned
# to true sizes below; its new tests sit under
# cap.
# security-25 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# ui-25 grew arch14/17/20 with its task-title
# budget pins + provenance comments, re-pinned
# below; its new test sits under the cap.
# db-25 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# api-25 (rebased over security-25/db-25/
# ui-25) grew arch14/15/16/20 likewise,
# re-pinned to true sizes below; its new
# tests sit under cap.
# arch-27 grew arch20 with its runner-boundary
# budget raise + provenance comment, re-pinned
# below; its new guard sits under cap.
# security-26 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# design-32 grew arch20 with its proof colour-role
# guard wiring raise, re-pinned below; its new
# guard sits under cap.
# ui-26 grew arch14/17/20 with its message-
# agent-title budget pins + provenance
# comments, re-pinned below; its new test
# sits under the cap.
# arch-28 grew arch20 likewise, re-pinned
# below; its new guard sits under cap.
# api-26 grew arch14/15/16/20 likewise,
# re-pinned to true sizes below; its new
# tests sit under cap.
# db-26 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# security-27 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# arch-29 grew arch20 likewise, re-pinned
# below; its new guard sits under cap.
# design-33 grew arch20 with its proof flat-surface
# guard wiring raise, re-pinned below; its new
# guard sits under cap.
# ui-27 grew arch14/17/20 with its room-
# header-title budget pins + provenance
# comments, re-pinned below; its new test
# sits under the cap.
# api-27 grew arch14/15/16/20 likewise,
# re-pinned to true sizes below; its new
# tests sit under cap.
# db-27 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# ui-28 grew arch14/17/20 with its room-
# count-title budget pins + provenance
# comments, re-pinned below; its new test
# sits under the cap.
# design-34 grew arch20 with its proof typography
# guard wiring raise, re-pinned below; its new
# guard sits under cap.
# api-28 grew arch14/15/16/20 likewise,
# re-pinned to true sizes below; its new
# tests sit under cap.
# security-28 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# db-28 grew arch14/15/16/18 likewise,
# re-pinned to true sizes below; its new tests
# sit under cap.
# arch-30 grew arch14/15/16/20 re-pinning
# db-28 growth on rebase, re-pinned below;
# its new guard sits under cap.
# arch-31 grew arch18/20 with its env-file
# boundary guard wiring raise, re-pinned
# below; its new guard sits under cap.
# ui-29 grew arch14/17/20 with its agent-
# count-title budget pins + provenance
# comments, re-pinned below (rebased over
# arch-31); its new test sits under cap.
# db-29 grew arch14/15/16/18/20 likewise
# (rebased over arch-31), re-pinned to true
# sizes below; its new tests sit under cap.
# security-29 grew arch14/15/16/18/20 likewise,
# re-pinned to true sizes below (rebased over
# ui-29/db-29); its new tests sit under cap.
# api-29 grew arch14/15/16/20 likewise
# (rebased over ui-29/db-29/security-29),
# re-pinned to true sizes below; its new
# tests sit under cap.
# ui-30 grew arch14/17/20 with its task-
# count-title budget pins + provenance
# comments, re-pinned below; its new
# test sits under cap.
# api-30 grew arch14/15/16/18/20 likewise
# (rebased over ui-30), re-pinned to true
# db-30 grew arch14/15/16/18/20 likewise
# (rebased over peers), re-pinned to true
# sizes below; its new tests sit under cap.
# arch-32 grew arch18/20 with its artifact
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# ui-31 grew arch14/17/20 with its agent-
# name-title budget pins + provenance
# comments, re-pinned below; its new
# test sits under cap.
# api-31 grew arch15/16/18 with its
# Trailer budget pins + provenance
# comments, re-pinned below; its new
# tests sit under cap.
# arch-33 grew arch18/20 with its checkout-
# source boundary guard wiring raise
# (rebased over peers), re-pinned below;
# guard under cap.
# ui-32 grew arch14/17/20 with its owner-
# token-title budget pins + provenance
# comments, re-pinned below; its new
# test sits under cap.
# api-32 grew arch14/15/16/18/20 with
# its Upgrade budget pins + provenance
# comments, re-pinned below; its new
# tests sit under cap.
# db-32 grew arch14/15/16/18/20 likewise
# (rebased over peers), re-pinned to true
# sizes below; its new tests sit under cap.
# ui-33 grew arch14/17/20 with its message-
# draft-title budget pins + provenance
# comments, re-pinned below; its new
# test sits under cap.
# security-32 grew arch14/15/16/18/20
# likewise (rebased over ui-33),
# re-pinned to true sizes below; its
# new tests sit under cap.
# db-33 fix grew arch14/15/16/18/20 likewise
# (rebased over peers), re-pinned to true
# sizes below; its new tests sit under cap.
# api-33 grew arch14/15/16/18/20 with
# its Want-Content-Digest budget pins +
# provenance comments, re-pinned below;
# its new tests sit under cap.
# arch-34 grew arch18/20 with its concurrency
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# design-39 grew arch20 with its proof
# selector/specificity guard wiring raise
# (rebased over peers), re-pinned below.
# arch-35 grew arch18/20 with its trigger-
# coverage guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# security-33 grew arch14/15/16/17/18
# likewise (rebased over db-34/api-34/
# ui-34/arch-35), re-pinned to true
# sizes below; its new tests sit
# under cap.
# arch-36 grew arch18/20 with its identity
# boundary guard wiring raise, re-pinned
# below; guard under cap.
# design-40 grew arch20 with its proof
# declaration-block guard wiring raise
# (rebased over arch-36), re-pinned below;
# guard under cap.
# design-41 grew arch20 with its proof
# value-shape guard wiring raise (rebased
# over peers), re-pinned below; guard
# under cap.
# security-34 grew arch14/15/16/18/20
# likewise, re-pinned to true sizes
# db-35 grew arch14/15/16/18/20 with its
# application-id guard budget pins +
# provenance comments (rebased over
# arch-36), re-pinned to true sizes
# api-35 grew arch14/15/16/18/20 with
# its Sec-WebSocket-Version budget
# pins + provenance comments (rebased
# over peers), re-pinned
# below; its new tests sit under cap.
# ui-35 grew arch14/17/20 with its
# cancel-reply-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# db-36 grew arch14/15/16/18/20 with its
# page-size guard budget pins +
# provenance comments, re-pinned to true
# sizes below; its new tests sit
# under cap.
# api-36 grew arch14/15/16/18/20 with
# its Sec-WebSocket-Protocol budget
# pins + provenance comments (rebased
# over peers), re-pinned
# below; its new tests sit under cap.
# security-35 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# ui-36 grew arch14/17/20 with its
# new-messages-pill-title budget
# pins + provenance comments
# (rebased over peers), re-pinned
# to true sizes below; its new
# test sits under cap.
# arch-37 grew arch18/20 with its execution-
# context guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# ui-37 grew arch14/17/20 with its
# retry-load-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# security-36 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# design-42 grew arch20 with its proof
# token-family guard wiring raise (rebased
# over security-36), re-pinned below; guard
# under cap.
# api-37 grew arch14/15/16/18/20 with
# its Sec-WebSocket-Extensions budget
# pins + provenance comments (rebased
# over ui-37), re-pinned
# below; its new tests sit under cap.
# arch-38 grew arch18/20 with its container
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# db-37 grew arch14/15/16/18/20 with its
# default-cache-size guard budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes below;
# its new tests sit under cap.
# arch-39 grew arch18/20 with its environment
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# design-43 grew arch18/20 with its proof
# token layer-spend guard wiring raise (rebased
# over arch-39), re-pinned below; guard under cap.
# ui-38 grew arch14/17/20 with its
# composer-count-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# security-37 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# api-38 grew arch14/15/16/18/20 with
# its Sec-WebSocket-Accept budget
# pins + provenance comments (rebased
# over peers), re-pinned below; its
# new tests sit under cap.
# db-38 grew arch14/15/16/18/20 with its
# schema-format guard budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes below;
# its new tests sit under cap.
# api-39 grew arch14/15/16/18/20 with
# its Early-Data budget pins +
# provenance comments (rebased over
# db-38), re-pinned below; its
# new tests sit under cap.
# db-39 grew arch14/15/16/18/20 with its
# reserved-header guard budget pins +
# provenance comments (rebased over
# api-39), re-pinned to true sizes below;
# its new tests sit under cap.
# ui-39 grew arch14/17/20 with its
# order-card-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# arch-40 grew arch18/20 with its strategy
# boundary guard wiring raise (rebased over
# ui-39), re-pinned below; guard under cap.
# design-44 grew arch18/20 with its proof
# selector layer-incidence guard wiring
# raise (rebased over arch-40), re-pinned
# below; its new test sits under cap.
# security-38 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# arch-41 grew arch18/20 with its run-name
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# security-39 grew arch14/15/16/18/20
# likewise (rebased over arch-41),
# re-pinned to true sizes below; its
# new tests sit under cap.
# design-45 grew arch18/20 with its proof
# property layer-incidence guard wiring
# raise (rebased over security-39),
# re-pinned below; test under cap.
# db-40 grew arch14/15/16/18/20 with its
# reserved-space guard budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes below;
# its new tests sit under cap.
# api-40 grew arch14/15/16/18/20 with
# its Signature-Input budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# ui-40 grew arch14/17/20 with its
# day-divider-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# design-46 grew arch18/20 with its proof
# pair layer-incidence guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# arch-42 grew arch18/20 with its needs
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# api-41 grew arch14/15/16/18/20 with
# its TE budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-41 grew arch14/15/16/18/20 with its
# incremental-vacuum guard budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes below;
# its new tests sit under cap.
# security-40 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# ui-41 grew arch14/17/20 with its
# order-badge-title budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new test under cap.
# security-41 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# ui-42 grew arch14/17/20 with its
# order-room-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# design-47 grew arch18/20 with its proof
# revisit value-change guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# db-42 grew arch14/15/16/18/20 with its
# stat-table guard budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes below;
# its new tests sit under cap.
# arch-43 grew arch18/20 with its env-level
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# api-42 grew arch14/15/16/18/20 with
# its Signature budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# security-42 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# arch-44 grew arch18/20 with its cache
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# design-48 grew arch18/20 with its proof
# selector-list grouping guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# ui-43 grew arch14/17/20 with its
# order-agent-title budget pins +
# provenance comments, re-pinned
# to true sizes below; its new
# test sits under cap.
# api-43 grew arch14/15/16/18/20 with
# its Repr-Digest budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# db-43 grew arch14/15/16/18/20 with
# its index-collate guard budget pins
# + provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# ui-44 grew arch14/17/20 with its
# task-section-count-title budget
# pins + provenance comments,
# re-pinned to true sizes below;
# its new test sits under cap.
# security-43 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# design-49 grew arch18/20 with its proof
# declaration-repetition guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# arch-45 grew arch18/20 with its delegation
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# api-44 grew arch14/15/16/18/20 with
# its Want-Repr-Digest budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# db-44 grew arch14/15/16/18/20 with
# its pk-desc guard budget pins
# + provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# design-50 grew arch18/20 with its proof
# declaration value-form guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# ui-45 grew arch14/17/20 with its
# message-id-title budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new test sits under cap.
# arch-46 grew arch18/20 with its anchor
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# security-44 grew arch14/15/16/18/20
# likewise (rebased over peers),
# re-pinned to true sizes below; its
# new tests sit under cap.
# api-45 grew arch14/15/16/18/20 with
# its HTTP2-Settings budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# db-45 grew arch14/15/16/20 with its
# extra-notnull budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# ui-45 re-pinned arch14/15/16/17/20
# true after peer growth left pins
# stale (CI 52764767359).
# arch-47 grew arch18/20 with its tag
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# ui-46 grew arch14/17/20 with its
# task-status-title budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new test sits under cap.
# design-51 grew arch18/20 with its proof
# inherited-property guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# db-46 grew arch14/15/16/20 with its
# extra-default budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# api-46 grew arch14/15/16/18/20 with
# its Content-MD5 budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# security-45 grew arch14/15/16/18/20
# with its X-Forwarded-Groups budget
# pins + provenance comments (rebased
# over peers), re-pinned to true sizes
# below; its new tests sit under cap.
# ui-47 grew arch14/17/20 with its
# task-agent-title budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new test sits under cap.
# security-46 grew arch14/15/16/18/20
# with its X-Auth-Request-User budget
# pins + provenance comments (rebased
# over peers), re-pinned to true sizes
# below; its new tests sit under cap.
# arch-48 grew arch18/20 with its document
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# api-47 grew arch14/15/16/18/20 with
# its Want-Digest budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# design-52 grew arch18/20 with its proof
# shorthand-reset guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# db-47 grew arch14/15/16/20 with its
# nonpositive-id budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# ui-48 grew arch14/17/18/20 with its
# agent-role-title budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new test sits under cap.
# arch-49 grew arch18/20 with its encoding
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# api-48 grew arch14/15/16/18/20 with
# its A-IM budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# design-53 grew arch18/20 with its proof
# signed-literal polarity guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# security-47 grew arch14/15/16/20 with its
# X-Auth-Request-Email budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# db-48 grew arch14/15/16/20 with its
# text-storage budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# ui-49 grew arch14/17/18/20 with its
# agent-row-name-title budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new test sits under cap.
# security-48 grew arch14/15/16/20 with its
# X-Auth-Request-Groups budget pins +
# provenance comments (rebased over
# peers), re-pinned to true sizes
# below; its new tests sit under cap.
# design-54 grew arch18/20 with its proof
# literal unit/dimension guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# api-49 grew arch14/15/16/18/20 with
# its Delta-Base budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# arch-50 grew arch18/20 with its whitespace
# boundary guard wiring raise (rebased over
# peers), re-pinned below; guard under cap.
# db-49 grew arch14/15/16/20 with its
# empty-payload budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# security-49 grew arch14/15/16/20 with
# its X-Auth-Request-Preferred-
# Username budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests sit
# under cap.
# design-55 grew arch18/20 with its proof
# literal precision/magnitude guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# api-50 grew arch14/15/16/18/20 with
# its Lock-Token budget pins +
# db-50 grew arch14/15/16/20 with its
# utf8-text budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# arch-51 grew arch18/20 with its duplicate-
# key boundary guard wiring raise (rebased
# over peers), re-pinned below; guard
# under cap.
# security-50 grew arch14/15/16/20 with
# its X-Auth-Request-Access-Token
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under cap.
# arch-52 grew arch18/20 with its key-
# spelling boundary guard wiring raise
# (rebased over peers), re-pinned below;
# guard under cap.
# design-56 grew arch18/20 with its proof
# embedded-identifier guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# db-51 grew arch14/15/16/18/20 with its
# nul-text budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# api-51 grew arch14/15/16/18/20 with
# its Depth budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# api-52 grew arch14/15/16/18/20 with
# its Timeout budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# design-57 grew arch18/20 with its proof
# BEM class-name morphology guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# security-51 grew arch14/15/16/20 with
# its X-Auth-Request-Id-Token
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under cap.
# db-52 grew arch14/15/16/18/20 with its
# control-text budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# design-58 grew arch18/20 with its proof
# property-name morphology guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# security-52 grew arch14/15/16/20 with
# its X-Forwarded-Preferred-Username
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under cap.
# db-53 grew arch14/15/16/18/20 with its
# created-stamp budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-54 grew arch14/15/16/18/20 with its
# task-status budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-55 grew arch14/15/16/18/20 with its
# future-created budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# api-53 grew arch14/15/16/18/20 with
# its If budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# api-54 grew arch14/15/16/18/20 with
# its Overwrite budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new tests sit under cap.
# security-53 grew arch14/15/16/20 with
# its Remote-Email budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# design-59 grew arch18/20 with its proof
# token-name morphology guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# arch-55 grew arch18/20 with its
# run-command budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new guard sits under cap.
# ui-54 grew arch14/17/18/20 with
# its task-text-title budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# test sits under cap.
# arch-56 grew arch18/20 with its
# step-sequence budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new guard sits under cap.
# ui-55 grew arch14/17/18/20 with
# its task-section-heading-title
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new test
# sits under cap.
# design-60 grew arch18/20 with its proof
# spacing-scale morphology guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# security-54 grew arch14/15/16/20 with
# its Remote-Name budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# api-55 grew arch14/15/16/18/20 with
# its Destination budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new tests sit under cap.
# arch-57 grew arch18/20 with its
# upload-input budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new guard sits under cap.
# security-54 fix restored 4 synthetic
# control lines its rebase dedupe ate
# (own CI 52794928692 red: arch18
# SyntaxError), re-pinned below.
# ui-56 grew arch14/17/18/20 with
# its task-panel-empty-title
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new test
# sits under cap.
# design-61 grew arch18/20 with its proof
# border-triple morphology guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# api-56 grew arch14/15/16/18/20 with
# its Apply-To-Redirect-Ref budget
# pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under cap.
# db-56 grew arch14/15/16/18/20 with
# its created-order budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# security-55 grew arch14/15/16/20
# with its X-Forwarded-Name budget
# pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# ui-57 grew arch14/17/18/20 with
# its order-card-label-title
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new test
# sits under cap.
# design-62 grew arch18/20 with its proof
# shadow/elevation morphology guard wiring
# raise (rebased over peers), re-pinned
# below; test under cap.
# security-56 grew arch14/15/16/18/20
# with its X-Forwarded-Roles budget
# pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# api-57 grew arch14/15/16/18/20 with
# its Position budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# db-57 grew arch14/15/16/18/20 with
# its created-parent budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# api-57 fix restored arch-58
# provenance clobbered by its API
# push race; arch20/arch18 pins
# re-pinned below.
# arch-59 grew arch18/20 with its
# runner-exact budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new guard sits under cap.
# design-63 grew arch18/20 with its proof
# outline morphology guard wiring raise
# (rebased over peers), re-pinned below;
# test under cap.
# security-57 grew arch14/15/16/18/20
# with its X-Forwarded-Access-Token
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# api-58 grew arch14/15/16/18/20 with
# its Ordering-Type budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# db-58 grew arch14/15/16/18/20 with
# its null-created budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# ui-58 grew arch14/17/18/20 with
# its order-badge-label-title
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new test
# sits under cap.
# security-58 grew arch14/15/16/18/20
# with its X-Forwarded-Id-Token
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# api-59 grew arch14/15/16/18/20 with
# its Schedule-Reply budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# db-59 grew arch14/15/16/18/20 with
# its null-default budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# ui-59 grew arch14/17/18/20 with
# its day-divider-label-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below; its
# new test sits under the cap.
# db-59 fix grew arch14/15/16/18
# with its rescope re-pins
# (rebased over peers),
# re-pinned below.
# ui-60 grew arch14/17/18/20 with
# its quote-agent-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below; its
# new test sits under the cap.
# api-60 grew arch14/15/16/18/20
# with its If-Schedule-Tag-Match
# budget pins + provenance
# comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# security-59 grew arch14/15/16/18/20
# with its X-Forwarded-Subject
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# db-60 grew arch14/15/16/18/20 with
# its null-reference budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# api-61 grew arch14/15/16/18/20
# with its Schedule-Tag budget
# pins + provenance comments
# (rebased over peers),
# re-pinned below; its new
# tests sit under cap.
# ui-61 grew arch14/17/18/20 with
# its quote-body-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below; its
# new test sits under the cap.
# security-60 grew arch14/15/16/18/20
# with its X-Authentik-Username
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# db-61 grew arch14/15/16/18/20 with
# its c1-text budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# ui-62 grew arch14/17/18/20 with
# its quote-id-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below; its
# new test sits under the cap.
# db-62 grew arch14/15/16/18/20 with
# its bidi-text budget pins +
# provenance comments (rebased over
# peers), re-pinned below; its new
# tests sit under cap.
# security-61 grew arch14/15/16/18/20
# with its X-Authentik-Email
# budget pins + provenance comments
# (rebased over peers), re-pinned
# below; its new tests sit under
# cap.
# api-62 grew arch14/15/16/18/20
# with its CalDAV-Timezones
# budget pins + provenance
# comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# db-63 grew arch14/15/16/18/20
# with its tag-text budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new tests sit under cap.
# db-64 grew arch14/15/16/18/20
# with its noncharacter-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-65 grew arch14/15/16/18/20
# with its private-use-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-66 grew arch14/15/16/18/20
# with its zero-width-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-67 grew arch14/15/16/18/20
# with its separator-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-69 grew arch14/15/16/18/20
# with its replacement-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-71 grew arch14/15/16/18/20
# with its invisible-operator-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-72 grew arch14/15/16/18/20
# with its deprecated-format-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-73 grew arch14/15/16/18/20
# with its object-replacement-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-74 grew arch14/15/16/18/20
# with its soft-hyphen-text
# budget pins + provenance
# comments (fresh clone at
# ad5b032), re-pinned below; its
# new tests sit under cap.
# db-75 grew arch14/15/16/18/20
# with its grapheme-joiner-text
# budget pins + provenance
# comments (fresh clone at
# eba70b6), re-pinned below; its
# new tests sit under cap.
# ui-63 grew arch14/17/18/20 with
# its mention-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below; its
# new test sits under the cap.
# security-62 grew arch14/15/16/20
# with its X-Authentik-Groups
# budget pins + provenance
# comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# api-63 grew arch14/15/16/18/20
# with its Brief budget pins +
# provenance comments (rebased
# over peers), re-pinned below;
# its new tests sit under cap.
# ui-64 grew arch14/17/18/20 with
# its room-topic-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# security-63 grew arch14/15/16/20
# with its X-Authentik-Uid
# budget pins + provenance
# comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# api-64 grew arch14/15/16/18/20
# with its Originator budget
# pins + provenance comments
# (rebased over peers),
# re-pinned below; its new
# tests sit under cap.
# ui-65 grew arch14/17/18/20 with
# its room-name-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# security-64 grew arch14/15/16/20
# with its X-Authentik-Jwt
# budget pins + provenance
# comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# ui-66 grew arch14/17/18/20 with
# its new-messages-pill-count-
# title budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# security-65 grew arch14/15/16/20
# with its X-Authentik-Name
# budget pins + provenance
# comments (rebased over
# peers), re-pinned below; its
# new tests sit under cap.
# ui-67 grew arch14/17/18/20 with
# its new-messages-pill-label-
# title budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-68 grew arch14/17/18/20 with
# its message-body-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-69 grew arch14/17/18/20 with
# its room-row-main-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-70 grew arch14/17/18/20 with
# its message-head-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-72 grew arch14/17/18/20 with
# its order-card-meta-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-73 grew arch14/17/18/20 with
# its order-card-head-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-76 grew arch14/17/18/20 with
# its task-panel-head-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-77 grew arch14/17/18/20 with
# its room-list-head-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# ui-79 grew arch14/17/18/20 with
# its task-panel-section-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# db-79 grew arch14/15/16/18/20
# with its specials-unassigned-text
# budget pins + provenance
# comments (fresh clone at
# 40f124f), re-pinned below; its
# new tests sit under cap.
# db-80 grew arch14/15/16/18/20
# with its unassigned-format-text
# budget pins + provenance
# comments (fresh clone at
# b91e0f7), re-pinned below; its
# new tests sit under cap.
# ui-81 grew arch14/17/18/20 with
# its task-panel-list-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# db-81 grew arch14/15/16/18/20
# with its shorthand-format-text
# budget pins + provenance
# comments (fresh clone at
# d61eb96), re-pinned below; its
# new tests sit under cap.
# ui-82 grew arch14/17/18/20 with
# its room-list-items-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below;
# its new test sits under the cap.
# db-82 grew arch14/15/16/18/20
# with its musical-format-text
# budget pins + provenance
# comments (fresh clone at
# 6f9dd90), re-pinned below; its
# new tests sit under cap.
# ui-83 grew arch14/17/18/20 with
# its room-list-title budget
# pins + provenance comments,
# re-pinned to the true merged
# sizes below; its new test
# sits under the cap.
# ui-84 grew arch14/17/18/20 with
# its room-list-section-title
# budget pins + provenance
# comments, re-pinned to the
# true merged sizes below; its
# new test sits under the cap.
# db-84 grew arch14/15/16/18/20
# with its egyptian-format-text
# budget pins + provenance
# comments (fresh clone at
# 7bbed04), re-pinned below; its
# new tests sit under cap.
# ui-85 grew arch14/17/18/20 with
# its agent-list-title budget
# pins + provenance comments,
# re-pinned to the true merged
# sizes below; its new test
# sits under the cap.
# ui-86 grew arch14/17/18/20 with
# its composer-meta-title budget
# pins + provenance comments,
# re-pinned to the true merged
# sizes below; its new test
# sits under the cap.
# ui-87 grew arch14/17/18/20 with
# its task-panel-title budget
# pins + provenance comments,
# re-pinned to the true merged
# sizes below; its new test
# sits under the cap.
# db-87 grew arch14/15/16/18/20
# with its mongolian-format-text
# budget pins + provenance
# comments (rebased over peers),
# re-pinned below; its new tests
# sit under cap.
# db-89 grew arch14/15/16/18/20
# with its arabic-format-text
# budget pins + provenance
# comments (rebased over design-94),
# re-pinned below; its new tests
# sit under cap.
# ui-90 grew arch14/17/18/20 with
# its app-header-identity-
# title budget pins +
# provenance comments
# (rebased over design-95),
# re-pinned to the true merged
# sizes below; its new test
# sits under the cap.
# db-90 grew arch14/15/16/18/20
# with its arabic-currency-mark-
# text budget pins + provenance
# comments (fresh clone at
# b463ff7), re-pinned below; its
# new tests sit under cap.
# ui-91 grew arch14/17/18/20 with
# its app-header-brand-title
# budget pins + provenance
# comments (fresh clone at
# ace7a23), re-pinned to the
# true sizes below; its new
# test sits under the cap.
# db-91 grew arch14/15/16/18/20
# with its arabic-end-of-ayah-
# text budget pins + provenance
# comments (fresh clone at
# ace7a23), re-pinned below; its
# new tests sit under cap.
# ui-93 grew arch14/17/18/20 with
# its app-header-subtitle-title
# budget pins + provenance
# comments (fresh clone at
# 87c5c7f), re-pinned to the
# true sizes below; its new
# test sits under the cap.
# db-95 grew arch14/15/16/18/20
# with its syriac-abbreviation-
# text budget pins + provenance
# comments (fresh clone at
# b7696c9), re-pinned below; its
# new tests sit under cap.
# db-99 grew arch14/15/16/18/20
# with its brahmi-number-joiner-
# text budget pins + provenance
# comments (fresh clone at
# a3ad34b), re-pinned below; its
# new tests sit under cap.
# db-103 grew arch14/15/16/18/20
# with its braille-blank-
# text budget pins + provenance
# comments (fresh clone at
# ab96a58), re-pinned below; its
# new tests sit under cap.
# db-105 grew arch14/15/16/18/20
# with its arabic-end-
# text budget pins + provenance
# comments (fresh clone at
# 675d1bc), re-pinned below; its
# new tests sit under cap.
# ui-104 grew arch14/17/18/20 with
# its app-header-title budget
# pins + provenance comments
# (fresh clone at 9e0c0aa),
# re-pinned to the true sizes
# below; its new test sits
# under the cap.
# ui-106 grew arch14/17/18/20 with
# its app-main-title budget
# pins + provenance comments
# (fresh clone at a0a9f97),
# re-pinned to the true sizes
# below; its new test sits
# under the cap.
PINNED = {
    "tests/arch04_internal_header_completeness.py": (285, 11749),
    "tests/arch07_entry_sql_guard.py": (249, 10175),
    "tests/arch11_include_graph_guard.py": (231, 8747),
    "tests/arch12_layer_direction_guard.py": (280, 12027),
    "tests/arch13_link_closure_guard.py": (354, 14724),
    "tests/arch14_entry_size_ratchet_guard.py": (1582, 51079),
    "tests/arch15_module_size_ratchet_guard.py": (1139, 41639),
    "tests/arch16_header_size_ratchet_guard.py": (1079, 38243),
    "tests/arch17_component_size_ratchet_guard.py": (660, 24937),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch20_automation_size_ratchet_guard.py": (1453, 50160),
    "tests/arch14_entry_size_ratchet_guard.py": (1582, 51079),
    "tests/arch15_module_size_ratchet_guard.py": (1139, 41639),
    "tests/arch16_header_size_ratchet_guard.py": (1079, 38243),
    "tests/arch17_component_size_ratchet_guard.py": (660, 24937),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch20_automation_size_ratchet_guard.py": (1453, 50160),
    "tests/arch17_component_size_ratchet_guard.py": (660, 24937),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch20_automation_size_ratchet_guard.py": (1453, 50160),
    "tests/arch14_entry_size_ratchet_guard.py": (1582, 51079),
    "tests/arch15_module_size_ratchet_guard.py": (1139, 41639),
    "tests/arch16_header_size_ratchet_guard.py": (1079, 38243),
    "tests/arch17_component_size_ratchet_guard.py": (660, 24937),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch18_test_size_ratchet_guard.py": (1580, 55851),
    "tests/arch20_automation_size_ratchet_guard.py": (1453, 50160),
    "tests/db09_fk_migration.py": (217, 8363),
    "tests/header_test.c": (735, 47630),
    "tests/security14_response_headers.py": (211, 7781),
    "tests/test01_facade_edge_test.c": (209, 9851),
}

# How far a pinned file may shrink below its pin before
# the pin must be tightened in the same push (the ratchet
# tooth), matching arch-17's component slack.
LINE_SLACK = 8
BYTE_SLACK = 512

# Floor below today's 216 test files, so a collapsed glob
# cannot pass vacuously even if PINNED were gutted with it.
MIN_TESTS = 200


def line_count(data):
    lines = data.count(b"\n")
    if data and not data.endswith(b"\n"):
        lines += 1
    return lines


def check(tests, pinned, min_tests=0):
    """tests: {path: bytes}; pinned as PINNED.

    Returns a list of problem strings; empty means the
    contract holds.
    """
    problems = []
    if len(tests) < min_tests:
        problems.append(
            "only %d test files found (floor %d); glob or "
            "tree collapsed" % (len(tests), min_tests)
        )
    for path in sorted(set(pinned) - set(tests)):
        problems.append(
            "%s: pinned test file missing -- remove its "
            "PINNED entry in this push if the test is gone"
            % path
        )
    for path in sorted(tests):
        data = tests[path]
        lines = line_count(data)
        nbytes = len(data)
        if not data:
            problems.append("%s: empty test file" % path)
            continue
        if path in pinned:
            line_pin, byte_pin = pinned[path]
            if lines > line_pin or nbytes > byte_pin:
                problems.append(
                    "%s: %d lines/%d bytes over pin %d/%d -- "
                    "split the new scenario into its own "
                    "test file, or raise the pin in "
                    "tests/arch18_test_size_ratchet_guard.py "
                    "with a named reason in this commit"
                    % (path, lines, nbytes, line_pin, byte_pin)
                )
            if lines <= LINE_CAP and nbytes <= BYTE_CAP:
                problems.append(
                    "%s: now under the %d-line/%d-byte cap "
                    "-- remove its PINNED entry in this push"
                    % (path, LINE_CAP, BYTE_CAP)
                )
            elif (line_pin - lines > LINE_SLACK
                    or byte_pin - nbytes > BYTE_SLACK):
                problems.append(
                    "%s: pin %d/%d is well over actual "
                    "%d/%d -- tighten the ratchet in this "
                    "push" % (path, line_pin, byte_pin,
                              lines, nbytes)
                )
        elif lines > LINE_CAP or nbytes > BYTE_CAP:
            problems.append(
                "%s: %d lines/%d bytes over cap %d/%d -- "
                "split the new scenario into its own test "
                "file, or pin it in "
                "tests/arch18_test_size_ratchet_guard.py "
                "with a named reason in this commit"
                % (path, lines, nbytes, LINE_CAP, BYTE_CAP)
            )
    return problems


def synthetic_controls():
    """Each negative case must be caught; the positive must pass."""
    pinned = {"tests/big.py": (250, 10000)}
    small = b"x\n" * 10
    big = b"y" * 39 + b"\n"
    big = big * 250  # 250 lines, 10000 bytes
    good = {"tests/small.py": small, "tests/big.py": big}
    cases = [
        ("positive", good, pinned, 0, False),
        ("unpinned over line cap",
         {"tests/small.py": b"x\n" * 201,
          "tests/big.py": big}, pinned, 0, True),
        ("unpinned over byte cap (minified stuffing)",
         {"tests/small.py": b"z" * 9001 + b"\n",
          "tests/big.py": big}, pinned, 0, True),
        ("pinned over pin",
         {"tests/small.py": small,
          "tests/big.py": big + b"y\n"}, pinned, 0, True),
        ("pinned file missing",
         {"tests/small.py": small}, pinned, 0, True),
        ("pinned now under cap, pin stale",
         {"tests/small.py": small,
          "tests/big.py": small}, pinned, 0, True),
        ("stale pin slack (ratchet tooth)",
         good, {"tests/big.py": (300, 20000)}, 0, True),
        ("empty test file",
         {"tests/small.py": b"",
          "tests/big.py": big}, pinned, 0, True),
        ("test floor", good, pinned, 99, True),
    ]
    failures = []
    for name, tests, case_pinned, floor, expect in cases:
        problems = check(tests, case_pinned, floor)
        if expect and not problems:
            failures.append("synthetic %r not caught" % name)
        if not expect and problems:
            failures.append(
                "synthetic %r wrongly flagged: %s" % (name, problems)
            )
    return failures


def main():
    failures = synthetic_controls()
    tests = {}
    for pattern in PATTERNS:
        for path in sorted(ROOT.glob(pattern)):
            if path.is_file():
                tests[path.relative_to(ROOT).as_posix()] = \
                    path.read_bytes()
    failures.extend(check(tests, PINNED, MIN_TESTS))
    if failures:
        for failure in failures:
            print("arch18-test-size-ratchet FAIL: %s" % failure)
        return 1
    largest = max(tests, key=lambda p: line_count(tests[p]))
    print("arch18-test-size-ratchet-ok (%d test files, "
          "%d pinned, largest %s %d lines)"
          % (len(tests), len(PINNED), largest,
             line_count(tests[largest])))
    return 0


if __name__ == "__main__":
    sys.exit(main())
