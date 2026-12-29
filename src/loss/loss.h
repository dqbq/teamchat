#ifndef TC_LOSS_H
#define TC_LOSS_H
/* arch-04 loss architecture: refactor loss is a VECTOR, never one scalar.
 * A step is done only when every class is zero; a green total must not
 * hide a golden diff behind a migration win (or vice versa).
 * Classes map to existing guards: golden=test-01 fixtures,
 * migration=old-DB fixture, api=golden API bodies + /api/wait,
 * security=security-01 input tests, ux=design-02 badge status truth. */
typedef struct {
    unsigned golden;    /* CLI/PAGE golden fixture diffs */
    unsigned migration; /* rows/columns lost or altered on DB upgrade */
    unsigned api;       /* plain-text API format / wake-signal breaks */
    unsigned security;  /* spoofing, XSS, impersonation paths opened */
    unsigned ux;        /* wrong status shown to owner (badge/order) */
} tc_loss;
tc_loss tc_loss_zero(void);
tc_loss tc_loss_add(tc_loss a, tc_loss b);
int tc_loss_any(tc_loss l);            /* 1 if any class > 0: step not done */
const char *tc_loss_class_name(int i); /* 0..4, NULL outside */
unsigned tc_loss_class(tc_loss l, int i);
#endif
