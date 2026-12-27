#ifndef PC_COMPOSITION_H
#define PC_COMPOSITION_H
#include "glyphs.h"
#ifndef SLIP_POLL
#define SLIP_POLL() ((void)0)
#endif
typedef struct { int x,y,w,h,turn,scale,align; } SlipBox;
static void slip_photo(uint8_t *out,int stride,const uint8_t *src,SlipBox b,int fit,int pan){
    int w=b.w,h=b.h;
    if(fit){
        if(w*3>h*4)w=h*4/3;else h=w*3/4;
        b.x+=(b.w-w)/2;b.y+=(b.h-h)/2;
    }
    // Camera images are 640 x 480. Never stretch one axis independently.
    int wide=w*3>=h*4;
    int sw=wide?640:480*w/h,sh=wide?640*h/w:480;
    int left=(640-sw)*pan/100,top=(480-sh)*pan/100;
    for(int y=0;y<h;y++){
        int sy=(2*y+1)*sh*128/h-128;
        if(sy<0)sy=0;
        if(sy>=479*256)sy=479*256-1;
        int fy=sy&255;
        const uint8_t *r=src+(top+(sy>>8))*640+left;
        for(int x=0;x<w;x++){
            int sx=(2*x+1)*sw*128/w-128;
            if(sx<0)sx=0;
            if(sx>=639*256)sx=639*256-1;
            int fx=sx&255,i=sx>>8;
            unsigned a=r[i]*(256-fx)+r[i+1]*fx,bottom=r[i+640]*(256-fx)+r[i+641]*fx;
            unsigned l=(a*(256-fy)+bottom*fy+32768)>>16;
            out[(b.y+y)*stride+b.x+x]=10+((l*200)>>8);
        }
        if(!(y&7))SLIP_POLL();
    }
}
static void slip_dot(uint8_t *out,int stride,SlipBox b,int u,int v){
    int x=b.turn==1?b.w-1-v:b.turn==2?b.w-1-u:b.turn==3?v:u;
    int y=b.turn==1?u:b.turn==2?b.h-1-v:b.turn==3?b.h-1-u:v;
    if((unsigned)x<(unsigned)b.w&&(unsigned)y<(unsigned)b.h)
        out[(b.y+y)*stride+b.x+x]=0;
}
static void slip_text(uint8_t *out,int stride,SlipBox b,const char *s,int wrap){
    int w=(b.turn&1)?b.h:b.w,h=(b.turn&1)?b.w:b.h;
    int n=0,space=0;
    while(s[n]){if(s[n]==' ')space=n;n++;}
    if(!n)return;
    int split=wrap&&space&&n*6*b.scale>w&&h>=22*b.scale;
    int longest=split?(space>n-space-1?space:n-space-1):n;
    int scale=b.scale;
    while(scale>1 && (longest*6*(scale-1)>=w||scale*11*(1+split)>h))scale--;
    int pitch=scale*6;
    if(pitch*longest>w)pitch=w/longest;
    int line=11*scale;
    for(int k=0;k<=split;k++){
        int start=k?space+1:0,count=split&&!k?space:n-start;
        int x0=(w-count*pitch)*b.align/2;
        int y0=(h-line*(1+split))/2+k*line+2*scale;
        for(int j=0;j<count;j++){
            int c=s[start+j];
            const uint8_t plus[]={8,8,62,8,8},comma[]={0,64,48,0,0};
            const uint8_t *g=c=='+'?plus:c==','?comma:glyphs[(c=='@'?'E':c=='['?'C':c)-32];
            for(int i=0;i<5;i++){
                unsigned bits=g[i];
                if(c=='@'&&(i==2||i==3))bits|=1u<<8;
                if(c=='['&&(i==1||i==2||i==3))bits|=1u<<9;
                for(int r=0;r<10;r++)if(bits&(1u<<r)){
                    int yy=r==8?(i==2?-1:-2):r==9?(i==1?8:7):r;
                    for(int dx=i*pitch/6;dx<(i+1)*pitch/6;dx++)for(int dy=0;dy<scale;dy++)
                        slip_dot(out,stride,b,x0+j*pitch+dx,y0+yy*scale+dy);
                }
            }
        }
    }
}
#endif
