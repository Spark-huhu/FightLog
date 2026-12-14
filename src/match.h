#pragma once
#include <stdlib.h>
#define PREVIEW_W 320
#define PREVIEW_H 180
#define PIX (PREVIEW_W*PREVIEW_H)
typedef unsigned char Frame[PIX];

// Focus on high-contrast strokes in the central menu. Ignore flat backgrounds.
static inline int score(const Frame ref, const Frame live) {
    int total=0,hit=0;
    for(int y=PREVIEW_H/6;y<5*PREVIEW_H/6;y++)
        for(int x=PREVIEW_W/5;x<4*PREVIEW_W/5;x++) {
            int i=y*PREVIEW_W+x;
            int a=ref[i]-ref[i-1], b=ref[i]-ref[i-PREVIEW_W];
            if(abs(a)+abs(b)<60) continue;
            total++;
            if(abs(a-live[i]+live[i-1])+abs(b-live[i]+live[i-PREVIEW_W])<46) hit++;
        }
    return total<200 ? -1 : hit*100/total;
}

typedef struct {
    int departed, different, matches;
} Watch;
static inline int finished(Watch *w,int similarity,int frames) {
    if(similarity<40) w->different++; else w->different=0;
    if(w->different>=10) w->departed=1;
    if(w->departed && frames>=100 && similarity>=78) w->matches++;
    else w->matches=0;
    return w->matches>=8;
}
