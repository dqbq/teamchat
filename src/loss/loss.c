#include "loss.h"
#include <stddef.h>
tc_loss tc_loss_zero(void) { tc_loss l = {0,0,0,0,0}; return l; }
tc_loss tc_loss_add(tc_loss a, tc_loss b) {
    tc_loss l = {a.golden+b.golden, a.migration+b.migration, a.api+b.api,
                 a.security+b.security, a.ux+b.ux};
    return l;
}
int tc_loss_any(tc_loss l) {
    return (l.golden|l.migration|l.api|l.security|l.ux) != 0;
}
const char *tc_loss_class_name(int i) {
    static const char *n[] = {"golden","migration","api","security","ux"};
    return (i>=0 && i<5) ? n[i] : NULL;
}
unsigned tc_loss_class(tc_loss l, int i) {
    unsigned v[] = {l.golden,l.migration,l.api,l.security,l.ux};
    return (i>=0 && i<5) ? v[i] : 0;
}
