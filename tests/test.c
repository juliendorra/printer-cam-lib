#include <assert.h>
#include <string.h>
#include "controls.h"
#include "receipt.h"
#include "composition.h"
int main(void){
    unsigned fr=1;
    assert(!strcmp(LANG("FR","EN"),"FR"));pc_language(&fr);assert(!fr);
    for(unsigned t=0;t<1500;t++)assert(pc_power_steps(t)==t/50);
    assert(pc_power_steps(1500)==30&&pc_power_steps(UINT32_MAX)==30);
    assert(pc_mm(736,80)==102&&pc_mm(820,80)==113);
    assert(pc_gap(0,3,8)==8&&pc_gap(2,3,8)==80);
    uint8_t src[PC_DOTS*4]={0},dst[PC_DOTS];
    for(unsigned i=0;i<PC_DOTS;i++)src[i*4+3]=i;
    pc_column(src,4,3,dst);
    for(unsigned i=0;i<PC_DOTS;i++)assert(dst[i]==(uint8_t)i);
    int dots=0;
    for(int i=0;i<16;i++)dots+=!pc_bayer(i%4,i/4,128);
    assert(dots==8);
    memset(src,255,sizeof src);
    for(int t=0;t<4;t++){
        slip_dot(src,4,(SlipBox){0,0,4,4,t,1,0},0,0);
    }
    assert(!(src[0]|src[3]|src[12]|src[15]));
    assert(src[5]==255);
    return 0;
}
