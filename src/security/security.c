/* security guard implementation: see security.h for the model. */
#include "security.h"

static int ascii_lower(int c) {
  return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

/* Compare name against a lowercase reserved word, ignoring ASCII
   case and spaces around (not inside) the name. Control bytes are
   already canonicalized to spaces at the API boundary, so a forged
   "brainGAS\n" arrives here as "brainGAS " and still matches. */
static int name_is(const char *name, const char *word) {
  size_t i = 0, j = 0;
  if (!name) return 0;
  while (name[i] == ' ') i++;
  while (word[j]) {
    if (ascii_lower((unsigned char)name[i]) != word[j]) return 0;
    i++; j++;
  }
  while (name[i] == ' ') i++;
  return name[i] == '\0';
}

int tc_security_is_reserved_agent(const char *name) {
  return name_is(name, "braingas") || name_is(name, "you") ||
         name_is(name, "owner");
}

int tc_security_public_post_allowed(const char *name) {
  size_t i, n;
  if (!name || !name[0]) return 0;
  /* security-03: a space-padded ordinary name (" security-02 ")
     is a distinct agent row that renders identically to the real
     one once HTML collapses the padding -- impersonation by
     whitespace, and a whitespace-only name passed as a blank
     identity. Reject any leading/trailing space and any control
     byte anywhere (the API boundary canonicalizes controls to
     spaces, so a forged "security-02\n" arrives padded and is
     caught here too). Internal single spaces ("John Smith")
     stay allowed; no existing exact name is affected. */
  n = 0;
  while (name[n]) n++;
  if (name[0] == ' ' || name[n - 1] == ' ') return 0;
  for (i = 0; i < n; i++) {
    unsigned char c = (unsigned char)name[i];
    if (c < 0x20 || c == 0x7f) return 0;
  }
  /* Coordinator and owner-role names are never claimable over the
     public endpoint. "you" is the owner's PAGE identity and stays
     allowed until an owner token replaces name-only identity. */
  if (name_is(name, "braingas") || name_is(name, "owner")) return 0;
  return 1;
}

int tc_security_body_allowed(size_t body_len) {
  return body_len <= TC_SECURITY_MAX_BODY;
}

int tc_security_rate_allow(tc_security_rate *r, long now,
                           long window_secs, int limit) {
  int i, in_window = 0;
  if (!r || limit <= 0) return 0;
  if (limit > TC_SECURITY_RATE_CAP) limit = TC_SECURITY_RATE_CAP;
  for (i = 0; i < r->count; i++)
    if (r->stamps[i] > now - window_secs && r->stamps[i] <= now)
      in_window++;
  if (in_window >= limit) return 0;
  r->stamps[r->head] = now;
  r->head = (r->head + 1) % TC_SECURITY_RATE_CAP;
  if (r->count < TC_SECURITY_RATE_CAP) r->count++;
  return 1;
}

const char *tc_security_headers(void) {
  /* security-11: Content-Security-Policy joins the block.
     The PAGE is one inline script/style element with inline
     handlers and no external resource, so script/style keep
     'unsafe-inline' (removing it needs a nonce/hash slice,
     not a header tweak) while everything else is pinned:
     no external scripts/objects, no framing (frame-ancestors
     backs X-Frame-Options in modern browsers), no <base>
     hijack, forms and fetches same-origin only. Defence in
     depth for the ngrok-exposed page; it does not fix
     owner impersonation, which needs real auth. */
  return "X-Content-Type-Options: nosniff\r\n"
         "X-Frame-Options: DENY\r\n"
         "Referrer-Policy: no-referrer\r\n"
         "Cache-Control: no-store\r\n"
         "Content-Security-Policy: default-src 'self'; "
         "script-src 'unsafe-inline'; "
         "style-src 'unsafe-inline'; "
         "img-src 'self' data:; connect-src 'self'; "
         "object-src 'none'; frame-ancestors 'none'; "
         "base-uri 'none'; form-action 'self'\r\n"
         /* security-12: Permissions-Policy denies every
            powerful-feature API the PAGE never uses
            (camera, microphone, geolocation, payment,
            usb, fullscreen, ...), empty allowlist, so
            injected or embedded content cannot even
            prompt for them. Header only, not auth. */
         "Permissions-Policy: accelerometer=(), "
         "autoplay=(), camera=(), display-capture=(), "
         "encrypted-media=(), fullscreen=(), "
         "geolocation=(), gyroscope=(), magnetometer=(), "
         "microphone=(), midi=(), payment=(), "
         "picture-in-picture=(), "
         "publickey-credentials-get=(), "
         "screen-wake-lock=(), usb=(), "
         "xr-spatial-tracking=()\r\n"
         /* security-13: COOP severs cross-origin
            opener handles, CORP stops other
            origins embedding our replies as
            subresources; PAGE is same-origin
            only. Headers only, not auth. */
         "Cross-Origin-Opener-Policy: same-origin\r\n"
         "Cross-Origin-Resource-Policy: same-origin\r\n";
}
