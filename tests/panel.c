#include <string.h>
#include <assert.h>
#include "controls.h"
#include "lcd.h"
#define BANK
enum { PANEL_W=240,PANEL_H=320,PANEL_PITCH=256,APX_DISPLAY_READY=1 };
static uint8_t panel_frame[256*320*3/2];
static uint16_t rgb[320*240];
static char text[8][32];
static unsigned fr,ready,indexed,nv21;
static unsigned apx_display_status(void){return ready;}
static void display_idle(void){}
static void poll(void){}
static int apx_display_blit_nv21(int x,int y,int w,int h,uint8_t *l,uint8_t *vu,int pitch){
    assert(!x&&!y&&w==240&&h==320&&pitch==256);
    assert(l==panel_frame&&vu==l+pitch*h);
    ++nv21;
    return 0;
}
#include "panel.h"

int pc_display_indexed(const uint8_t *data,const uint16_t *palette,unsigned count){
    assert(ready&&count&&count<=255);
    for(unsigned y=0;y<240;y++)for(unsigned x=0;x<320;x++){
        unsigned ix=data[(319-x)*240+y];
        assert(ix<count);
        unsigned p=rgb[y*320+x];
#ifndef PC_RGB565
        p=p<256?((p>>3)<<11 | (p>>2)<<5 | (p>>3)):accents[p-256];
#endif
        assert(palette[ix]==p);
    }
    ++indexed;
    return 0;
}

int main(void){
    init_panel();
    box(rgb,0,0,320,240,INK);
    label(rgb,6,9,"EXQUISITE CORPSE",MINT);
    label_step(rgb,3,33,"D@RIVE #",CYAN,11);
    action_label(KEY_BACK,"BACK");
    rgb[0]=WHITE;rgb[319]=CYAN;rgb[239*320]=MINT;
    memset(panel_frame,0xa5,sizeof panel_frame);
    present();
    assert(!indexed&&!nv21&&panel_frame[0]==0xa5);
    ready=1;
    present();
#ifdef PC_FORCE_NV21
    assert(!indexed&&nv21==1);
    /* A flat white frame must use the old padded luma and VU layout. */
    box(rgb,0,0,320,240,WHITE);
    present();
    assert(panel_frame[0]==255&&panel_frame[319*256+239]==255);
    assert(panel_frame[320*256]==128&&panel_frame[320*256+159*256+239]==128);
#else
    assert(indexed==1&&!nv21&&panel_frame[76800]==0xa5);
#ifdef PC_RGB565
    for(unsigned i=0;i<320*240;i++)rgb[i]=i%255;
    present();
    assert(indexed==2&&!nv21);
    rgb[320*240-1]=65535;
    present();
    assert(indexed==2&&nv21==1);
    for(unsigned i=0;i<320*240;i++)rgb[i]=65535-i%255;
    present();
    assert(indexed==3&&nv21==1);
#else
    for(unsigned i=0;i<320*240;i++)rgb[i]=i%COLOURS;
    present();
    assert(indexed==2&&!nv21);
#endif
#endif
    return 0;
}
