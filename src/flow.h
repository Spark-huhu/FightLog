#pragma once
#include "match.h"
#include <math.h>
typedef struct { int x,y,w,h; const unsigned char *ref; } Patch;
#include "profile.h"
enum Stage {HOME, MENU, CFN, LIST, WATCH, VERSUS, ROUND_ONE, HUD, REPLAY, LEAVE, BACK, STAGES};
typedef struct { int at[STAGES], hits[STAGES]; } Flow;

// Normalized correlation tolerates brightness changes. Search ±2 preview pixels.
static inline int patchScore(const Frame frame,const Patch *p){
    int n=p->w*p->h;
    double a=0,aa=0,best=0;
    for(int j=0;j<n;j++){int x=p->ref[j];a+=x;aa+=x*x;}
    double va=aa-a*a/n;
    if(va<25*n)return 0;
    for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
        int b=0,bb=0,ab=0;
        for(int y=0;y<p->h;y++){
            const unsigned char *row=frame+(p->y+y+dy)*320+p->x+dx;
            const unsigned char *r=p->ref+p->w*y;
            for(int x=0;x<p->w;x++){
                int v=row[x]; b+=v;bb+=v*v;ab+=v*r[x];
            }
        }
        double vb=bb-(double)b*b/n;
        if(vb<25*n)continue;
        double corr=(ab-a*b/n)/sqrt(va*vb);
        if(corr>best)best=corr;
    }
    return (int)(100*best+0.5);
}
static inline int similarity(const Frame frame,int id){
    return patchScore(frame,patches+(id==BACK?LIST:id));
}
static inline void resetFlow(Flow *f){
    for(int i=0;i<STAGES;i++){f->at[i]=-1;f->hits[i]=0;}
}
static inline void observe(Flow *f,const Frame frame,int i){
    for(int k=0;k<STAGES;k++){
        if(f->at[k]>=0)continue;
        if(k<REPLAY && f->at[REPLAY]>=0)continue;
        if(k==LIST && f->at[WATCH]>=0)continue;
        if(k==REPLAY && (f->at[HUD]<0 || i-f->at[HUD]<100))continue;
        if((k==LEAVE||k==BACK) && f->at[REPLAY]<0)continue;
        int threshold=k==HUD?72:k==ROUND_ONE?64:82;
        int required=k==LEAVE?1:k==REPLAY?8:k==HUD?4:2;
        if(similarity(frame,k)>=threshold)f->hits[k]++;
        else f->hits[k]=0;
        if(f->hits[k]>=required)f->at[k]=i-required+1;
    }
}
static inline void scanFlow(const unsigned char *data,int n,int *out){
    Flow f;resetFlow(&f);
    for(int i=0;i<n;i++)observe(&f,data+(size_t)i*PIX,i);
    for(int k=0;k<STAGES;k++)out[k]=f.at[k];
}
