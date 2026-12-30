/* security module unit test (security-02): reserved-name guard,
   body limit, rate window, header block. Pure logic, no server. */
#include <stdio.h>
#include <string.h>
#include "../src/security/security.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

int main(void) {
  /* Reserved identity classification: case/space variants count. */
  CHECK(tc_security_is_reserved_agent("brainGAS"));
  CHECK(tc_security_is_reserved_agent("BRAINGAS"));
  CHECK(tc_security_is_reserved_agent("  brainGAS "));
  CHECK(tc_security_is_reserved_agent("you"));
  CHECK(tc_security_is_reserved_agent(" Owner"));
  CHECK(!tc_security_is_reserved_agent("brainGAS2"));
  CHECK(!tc_security_is_reserved_agent("brain GAS"));
  CHECK(!tc_security_is_reserved_agent("prover"));
  CHECK(!tc_security_is_reserved_agent(""));
  CHECK(!tc_security_is_reserved_agent(NULL));

  /* Public POST: coordinator/owner-role names rejected in every
     variant, owner PAGE name and ordinary names allowed. */
  CHECK(!tc_security_public_post_allowed("brainGAS"));
  CHECK(!tc_security_public_post_allowed("BrainGas"));
  CHECK(!tc_security_public_post_allowed(" brainGAS  "));
  CHECK(!tc_security_public_post_allowed("owner"));
  CHECK(!tc_security_public_post_allowed("OWNER"));
  CHECK(tc_security_public_post_allowed("you"));
  CHECK(tc_security_public_post_allowed("prover"));
  CHECK(tc_security_public_post_allowed("security-02"));
  CHECK(!tc_security_public_post_allowed(""));
  CHECK(!tc_security_public_post_allowed(NULL));

  /* security-03: padded/blank/control names are impersonation
     shapes, not identities. Exact and internal-space names pass. */
  CHECK(!tc_security_public_post_allowed(" security-02"));
  CHECK(!tc_security_public_post_allowed("security-02 "));
  CHECK(!tc_security_public_post_allowed("  prover  "));
  CHECK(!tc_security_public_post_allowed("   "));
  CHECK(!tc_security_public_post_allowed(" you "));
  CHECK(!tc_security_public_post_allowed("security-02\n"));
  CHECK(!tc_security_public_post_allowed("security\t-02"));
  CHECK(tc_security_public_post_allowed("John Smith"));

  /* Body limit boundary. */
  CHECK(tc_security_body_allowed(0));
  CHECK(tc_security_body_allowed(TC_SECURITY_MAX_BODY));
  CHECK(!tc_security_body_allowed(TC_SECURITY_MAX_BODY + 1));

  /* Rate window: limit hits pass, next inside window rejected,
     rejected hit is not recorded, old hits expire. */
  tc_security_rate r = {0};
  CHECK(tc_security_rate_allow(&r, 100, 60, 3));
  CHECK(tc_security_rate_allow(&r, 110, 60, 3));
  CHECK(tc_security_rate_allow(&r, 120, 60, 3));
  CHECK(!tc_security_rate_allow(&r, 130, 60, 3));
  CHECK(!tc_security_rate_allow(&r, 159, 60, 3));
  CHECK(tc_security_rate_allow(&r, 161, 60, 3)); /* 100 expired */
  CHECK(!tc_security_rate_allow(&r, 162, 60, 0));
  CHECK(!tc_security_rate_allow(NULL, 162, 60, 3));

  /* Header block carries every guard, CRLF terminated. */
  const char *h = tc_security_headers();
  CHECK(strstr(h, "X-Content-Type-Options: nosniff\r\n") != NULL);
  CHECK(strstr(h, "X-Frame-Options: DENY\r\n") != NULL);
  CHECK(strstr(h, "Referrer-Policy: no-referrer\r\n") != NULL);
  CHECK(strstr(h, "Cache-Control: no-store\r\n") != NULL);
  /* security-11: CSP pins everything but the inline page. */
  CHECK(strstr(h, "Content-Security-Policy: default-src 'self'; "
                  "script-src 'unsafe-inline'; "
                  "style-src 'unsafe-inline'; "
                  "img-src 'self' data:; connect-src 'self'; "
                  "object-src 'none'; frame-ancestors 'none'; "
                  "base-uri 'none'; form-action 'self'\r\n") != NULL);
  /* security-12: Permissions-Policy denies unused APIs. */
  CHECK(strstr(h, "Permissions-Policy: accelerometer=(), "
                  "autoplay=(), camera=(), "
                  "display-capture=(), "
                  "encrypted-media=(), fullscreen=(), "
                  "geolocation=(), gyroscope=(), "
                  "magnetometer=(), microphone=(), "
                  "midi=(), payment=(), "
                  "picture-in-picture=(), "
                  "publickey-credentials-get=(), "
                  "screen-wake-lock=(), usb=(), "
                  "xr-spatial-tracking=()\r\n") != NULL);
  /* security-13: COOP/CORP pin cross-origin use. */
  CHECK(strstr(h, "Cross-Origin-Opener-Policy: "
                  "same-origin\r\n") != NULL);
  CHECK(strstr(h, "Cross-Origin-Resource-Policy: "
                  "same-origin\r\n") != NULL);

  if (fails) { printf("security-module FAIL %d\n", fails); return 1; }
  printf("security-module-ok\n");
  return 0;
}
