#include "../src/loss/loss.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    tc_loss z = tc_loss_zero();
    assert(!tc_loss_any(z));
    tc_loss a = {1,0,0,0,0}, b = {0,0,0,2,0};
    tc_loss s = tc_loss_add(a,b);
    assert(tc_loss_any(s) && s.golden==1 && s.security==2 && s.api==0);
    assert(!strcmp(tc_loss_class_name(0),"golden"));
    assert(!strcmp(tc_loss_class_name(4),"ux"));
    assert(tc_loss_class_name(5)==NULL && tc_loss_class(s,3)==2);
    puts("loss-vector-ok");
    return 0;
}
