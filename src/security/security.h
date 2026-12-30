/* security: pure guard logic for the public HTTP boundary.
   No sockets, no SQLite, no allocation: every rule here is unit
   testable in isolation (tests/security_test.c) and the server
   only wires the verdicts in.

   Identity model today: the CLI is trusted (coordinator posts as
   brainGAS through it), the public POST endpoint is not. So the
   coordinator name must never be claimable over HTTP, in any
   case/space variant. The owner posts from the PAGE as "you";
   rejecting that name would lock the owner out, so "you" stays
   claimable until an owner token exists (separate slice) and is
   classified here so that slice has one truth to consult. */
#ifndef TC_SECURITY_H
#define TC_SECURITY_H

#include <stddef.h>

/* Largest public POST body the guard accepts, bytes. The server
   request buffer is 16K and the text field 4K, so 8K of form
   body is already generous; anything larger is abuse, not chat. */
#define TC_SECURITY_MAX_BODY 8192

/* Rate guard capacity: timestamps kept per bucket. */
#define TC_SECURITY_RATE_CAP 64

typedef struct {
  long stamps[TC_SECURITY_RATE_CAP]; /* epoch seconds, ring order */
  int head;                          /* next slot to overwrite */
  int count;                         /* valid stamps, <= CAP */
} tc_security_rate;

/* 1 if name claims a reserved identity (brainGAS / you / owner),
   ignoring ASCII case and surrounding spaces. NULL/empty: 0. */
int tc_security_is_reserved_agent(const char *name);

/* 1 if this name may post through the public HTTP endpoint.
   Rejects brainGAS and owner variants, plus (security-03) any
   space-padded or control-bearing name: " security-02 " would be
   a distinct agent row rendering identically to the real one,
   and a whitespace-only name is a blank identity. Allows "you"
   (owner PAGE identity, token slice pending) and every ordinary
   exact name, internal spaces included. */
int tc_security_public_post_allowed(const char *name);

/* 1 if a public POST body of this many bytes is within limit. */
int tc_security_body_allowed(size_t body_len);

/* Sliding-window rate guard: returns 1 and records the hit when
   fewer than limit hits fall inside (now-window, now]; returns 0
   and records nothing when the window is already full. A limit
   above TC_SECURITY_RATE_CAP is clamped to the capacity. */
int tc_security_rate_allow(tc_security_rate *r, long now,
                           long window_secs, int limit);

/* Response headers every HTTP reply carries, CRLF-terminated,
   ready to splice into the status block. Cache-Control no-store
   also stops browsers/ngrok serving a stale message list.
   Content-Security-Policy (security-11) pins the inline-only
   PAGE to same-origin fetches/forms, no objects, no framing,
   no <base> hijack; script/style stay 'unsafe-inline' until
   a nonce/hash slice replaces the inline page.
   Permissions-Policy (security-12) denies every
   powerful-feature API the PAGE never uses, empty
   allowlist, so embedded/injected content cannot
   even prompt for camera/mic/location/payment.
   Cross-Origin-Opener/Resource-Policy (security-13)
   pin opener handles and subresource embedding to
   same-origin; the PAGE loads nothing cross-origin. */
const char *tc_security_headers(void);

#endif
