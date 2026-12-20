#pragma once
#include "lite.h"
#include <string.h>

#define MAX_MATCHES 99
// Compare the small ID line across this run only. No OCR or persistent player data.
typedef struct { unsigned char data[8*24]; } ReplayID;
static inline int readID(ReplayID *id,const Frame f){
    int ink=0;
    for(int y=0;y<8;y++){
        memcpy(id->data+y*24,f+(y+22)*320+65,24);
        for(int x=0;x<24;x++)ink+=id->data[y*24+x]>85;
    }
    return ink>=16 && ink<130;
}
static inline int knownID(const ReplayID *ids,int count,const Frame f){
    for(int i=0;i<count;i++){
        Patch p={65,22,24,8,ids[i].data};
        if(patchScore(f,&p)>=96)return 1;
    }
    return 0;
}

static inline int selectedRow(const Frame f){
    static const Patch list={77,11,19,7,ref_list};
    if(patchScore(f,&list)<82)return -1;
    int result=-1;
    for(int r=0;r<6;r++){
        int y=43+(r*102+2)/5,bright=0;
        for(int j=y-5;j<y+5;j++)
            for(int x=25;x<295;x+=3)bright+=f[j*320+x]>150;
        if(bright>425){
            if(result!=-1)return -1;
            result=r;
        }
    }
    return result;
}

enum NavStage { CHECK_END, CHECK_EXIT, CHECK_LIST, CHECK_NEXT, CHECK_DETAIL, FINISHED };
enum NavAction { IDLE, MOVE_DOWN, PRESS_F, NEXT_READY, FALLBACK_DOWN, LIST_READY };
typedef struct {
    enum NavStage stage;
    int stable, row, candidate, returnOnly, unchanged, retryDown;
    unsigned char before[6][12][46];
} Navigation;

// Scroll may leave the highlight in place. Require the list contents to change.
static inline int listChanged(const Navigation *nav,const Frame f){
    int changed=0;
    for(int r=0;r<6;r++){
        int delta=0;
        for(int j=0;j<12;j++)for(int x=0;x<46;x++)
            delta+=abs(nav->before[r][j][x]-f[(38+r*20+j)*320+252+x]);
        if(delta>46*12*3)changed++;
    }
    return changed>=2;
}
static inline enum NavAction advanceMenu(Navigation *nav,const Frame f){
    static const Patch again={108,79,104,20,ref_replay},exitItem={108,79,104,20,ref_leave};
    static const Patch detail={33,21,20,9,ref_detail},watch={126,85,68,14,ref_watch};
    int row=-1,ok=0;
    switch(nav->stage){
    case CHECK_END:
        ok=patchScore(f,&again)>=82;
        break;
    case CHECK_EXIT:
        ok=patchScore(f,&exitItem)>=82;
        break;
    case CHECK_LIST:
    case CHECK_NEXT:
        row=selectedRow(f);
        if(row!=nav->candidate){nav->stable=0;nav->candidate=row;}
        ok=row>=0;
        if(nav->stage==CHECK_NEXT)
            ok=ok && (row==nav->row+1 || (row==nav->row && listChanged(nav,f)));
        break;
    case CHECK_DETAIL:
        ok=patchScore(f,&detail)>=82 && patchScore(f,&watch)>=88;
        break;
    case FINISHED:return IDLE;
    }
    // A keyboard layout may use the arrow instead of S. Retry only
    // while the same end item or unchanged list row remains selected.
    if(nav->retryDown){
        int same=(nav->stage==CHECK_EXIT && !ok && patchScore(f,&again)>=82) ||
                 (nav->stage==CHECK_NEXT && !ok && row==nav->row && !listChanged(nav,f));
        if(!same)nav->retryDown=0;
        else if(++nav->unchanged>=12){
            nav->retryDown=0;
            return FALLBACK_DOWN;
        }
    }
    if(!ok){nav->stable=0;return IDLE;}
    if(++nav->stable<3)return IDLE;
    nav->stable=0;
    enum NavStage previous=nav->stage;
    nav->stage=(enum NavStage)(previous+1);
    if(previous==CHECK_LIST && nav->returnOnly){
        nav->stage=FINISHED;
        return LIST_READY;
    }
    if(previous==CHECK_LIST || previous==CHECK_END){
        nav->retryDown=1;
        nav->unchanged=0;
    }
    if(previous==CHECK_LIST){
        nav->row=row;
        for(int r=0;r<6;r++)for(int j=0;j<12;j++)
            memcpy(nav->before[r][j],f+(38+r*20+j)*320+252,46);
    }
    if(previous==CHECK_DETAIL)return NEXT_READY;
    return previous==CHECK_LIST || previous==CHECK_END ? MOVE_DOWN : PRESS_F;
}
