#pragma once
#include "flow.h"

// Two samples per second. Only accept the selected watch button on the details page.
typedef struct {int selected,playing,menu;} Lite;
enum Action { WAIT_FRAME, START_REPLAY, END_REPLAY };
static inline int liteStep(Lite *s,const Frame f,int tick){
    static const Patch detail={33,21,20,9,ref_detail};
    static const Patch watch={126,85,68,14,ref_watch};
    static const Patch hud={153,28,14,15,ref_hud};
    static const Patch replay={108,79,104,20,ref_replay};
    if(!s->playing){
        if(patchScore(f,&detail)>=82 && patchScore(f,&watch)>=88)s->selected++;
        else s->selected=0;
        if(s->selected>=2){s->playing=1;return START_REPLAY;}
    }else if(s->playing==1){
        if(patchScore(f,&hud)>=72)s->menu++;
        else s->menu=0;
        if(s->menu>=2){s->playing=tick;s->menu=0;}
    }else if(tick-s->playing>=40){
        if(patchScore(f,&replay)>=82)s->menu++;
        else s->menu=0;
        if(s->menu>=4)return END_REPLAY;
    }
    return WAIT_FRAME;
}
