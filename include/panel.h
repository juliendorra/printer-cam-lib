/* Adjacent colours let the display draw a travelling highlight without
 * interpolating RGB inside the frame loop. */
#ifdef PC_RGB565
enum { INK=0x44,MINT=0xbfe9,CYAN=0x5fff,WHITE=0xffff,COLOURS=65536 };
#else
enum { INK=256,MINT=257,CYAN=258,WHITE=255 };
static const uint16_t accents[]={0x0044,0xbfe9,0x5fff,
    0x02eb,0x03af,0x0492,0x0556,0x1639,0x2efc,0x47bf,0x5fff};
enum { PULSE_BASE=CYAN+1, COLOURS=256+sizeof accents/sizeof accents[0] };
#endif
/* 0xff is the controller's run marker, including in an otherwise raw frame. */
enum { PC_RUN=255 };
static uint8_t pc_lookup[COLOURS] BANK;
static uint16_t pc_colours[PC_RUN] BANK;
static unsigned pc_used;
int pc_display_indexed(const uint8_t *,const uint16_t *,unsigned);
static void init_panel(void){
#ifdef PC_RGB565
    memset(pc_lookup,PC_RUN,sizeof pc_lookup);
    pc_used=0;
#else
    /* The existing grey ramp has 64 distinct RGB565 words, including white. */
    for(unsigned i=0;i<256;i++){
        pc_lookup[i]=i>>2;
        pc_colours[i>>2]=(i>>3)*2049u+((i>>2)<<5);
    }
    pc_used=64;
    _Static_assert(COLOURS-256+64<=PC_RUN,"Too many panel accents");
    for(unsigned i=256;i<COLOURS;i++){
        pc_lookup[i]=pc_used;
        pc_colours[pc_used++]=accents[i-256];
    }
#endif
}
static int pc_pack_panel(void){
#ifdef PC_RGB565
    /* Clear only the entries touched last time, even after palette overflow. */
    while(pc_used)pc_lookup[pc_colours[--pc_used]]=PC_RUN;
#endif
    for(unsigned y=0;y<240;y++){
        for(unsigned x=0;x<320;x++){
            unsigned p=rgb[y*320+x];
            unsigned id=pc_lookup[p];
#ifdef PC_RGB565
            if(id==PC_RUN){
                if(pc_used==PC_RUN)return 0;
                id=pc_used++;
                pc_lookup[p]=id;
                pc_colours[id]=p;
            }
#endif
            panel_frame[(319-x)*240+y]=id;
        }
        if(!(y%16))poll();
    }
    return 1;
}
#if defined(PC_RGB565) || defined(PC_FORCE_NV21)
static uint32_t pc_component(unsigned p){
#ifndef PC_RGB565
    p=pc_colours[pc_lookup[p]];
#endif
    unsigned r=(p>>11)*255/31,g=((p>>5)&63)*255/63,b=(p&31)*255/31;
    unsigned l=(77*r+150*g+29*b+128)>>8;
    return l|(r<<10)|(b<<20);
}
static void pc_nv21(void){
    for(unsigned y=0;y<240;y+=2){
        for(unsigned x=0;x<320;x+=2){
            const uint16_t *src=rgb+y*320+x;
            uint32_t a=pc_component(src[0]),b=pc_component(src[1]);
            uint32_t c=pc_component(src[320]),d=pc_component(src[321]);
            uint8_t *out=panel_frame+(318-x)*PANEL_PITCH+y;
            out[PANEL_PITCH]=a;out[0]=b;
            out[PANEL_PITCH+1]=c;out[1]=d;
            uint32_t sum=a+b+c+d;
            int lum=sum&1023,red=(sum>>10)&1023,blue=sum>>20;
            unsigned k=PANEL_H*PANEL_PITCH+(159-x/2)*PANEL_PITCH+y;
            panel_frame[k]=128+(red-lum)*182/1024;
            panel_frame[k+1]=128+(blue-lum)*144/1024;
        }
        if(!(y%16))poll();
    }
    apx_display_blit_nv21(0,0,PANEL_W,PANEL_H,panel_frame,panel_frame+PANEL_PITCH*PANEL_H,PANEL_PITCH);
}
#endif
static void present(void){
    display_idle();
    if(apx_display_status()!=APX_DISPLAY_READY)return;
#ifndef PC_FORCE_NV21
    if(pc_pack_panel()){
        pc_display_indexed(panel_frame,pc_colours,pc_used);
        return;
    }
#endif
#if defined(PC_RGB565) || defined(PC_FORCE_NV21)
    pc_nv21();
#endif
}
static void center(int y,const char *s,int ink){label(rgb,160-6*(int)strlen(s),y,s,ink);}
static void notice(const char *s){
    box(rgb,0,0,320,240,INK);center(112,s,MINT);present();display_idle();
}

/* Key silhouettes follow the 211646 case. Movement arrows are filled and
 * stay on the photograph's margins. These outlined keys stay in the HUD. */
enum KeyIcon { KEY_UP,KEY_DOWN,KEY_SHUTTER,KEY_BACK,KEY_PRINT,KEY_MODE,KEY_POWER };
static const uint16_t key_pixels[][9]={
    {0x030,0x030,0x078,0x048,0x0cc,0x084,0x186,0x102,0x1fe},
    {0x1fe,0x102,0x186,0x084,0x0cc,0x048,0x078,0x030,0x030},
    {0x078,0x186,0x102,0x231,0x279,0x231,0x102,0x186,0x078},
    {0x040,0x0c0,0x1fc,0x0c6,0x043,0x003,0x006,0x18e,0x0fc},
    {0x0fc,0x084,0x0fc,0x3ff,0x303,0x3ff,0x084,0x084,0x0fc},
    {0x1fe,0x201,0x285,0x2cd,0x2b5,0x285,0x285,0x201,0x1fe},
    {0x030,0x030,0x132,0x231,0x231,0x201,0x102,0x186,0x078}
};
static void icon(int x,int y,enum KeyIcon key){
    for(int j=0;j<9;j++)for(int i=0;i<10;i++)
        if(key_pixels[key][j]&(512>>i))box(rgb,x+2*i,y+2*j,2,2,MINT);
}
static void action_label(enum KeyIcon key,const char *s){
    int right=key==KEY_BACK||key==KEY_PRINT;
    int y=key==KEY_BACK||key==KEY_UP?198:219;
    icon(right?295:5,y,key);
    if(key==KEY_UP)icon(27,y,KEY_DOWN);
    int x=right?290-12*(int)strlen(s):key==KEY_UP?53:31;
    label(rgb,x,y+2,s,WHITE);
}
static void mode_label(const char *s){
    icon(5,1,KEY_MODE);label(rgb,31,3,s,CYAN);
}
static void sensor_problem(void){
    box(rgb,0,0,320,240,INK);
    for(int row=0;row<8;row++)label(rgb,5,8+21*row,text[row],WHITE);
    action_label(KEY_SHUTTER,LANG("R@ESSAYER","RETRY"));
    icon(180,219,KEY_POWER);label(rgb,206,221,LANG("1,5 S","1.5 S"),WHITE);
    present();
}

/* Each byte carries length minus one and a four-bit colour index. */
static int pc_splash(const uint8_t *runs,unsigned count,const uint16_t *palette,unsigned colours){
    unsigned dst=0;
    for(unsigned i=0;i<count;i++){
        unsigned run=runs[i],n=1+(run>>4);
        if(n>320*240-dst || (run&15)>=colours)return 0;
        uint16_t ink=palette[run&15];
        while(n--)rgb[dst++]=ink;
        if(!(i&1023))poll();
    }
    return dst==320*240;
}
