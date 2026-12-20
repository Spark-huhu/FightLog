#pragma once
#include "batch.h"
#include "route_profile.h"

#include "inbox_profile.h"

// A startup announcement can interrupt navigation. Return once and
// rediscover the visible menu instead of assuming where Esc will land.
enum RouteStep { FIND_ENTRY, WAIT_HOME, WAIT_GRID, WAIT_CFN_TILE, WAIT_NETWORK,
                 WAIT_REPLAY_CARD, WAIT_PERSONAL, WAIT_TAB, WAIT_FIRST, WAIT_WATCH, ROUTE_READY };
enum RouteInput { NO_INPUT, TITLE_F, OPEN_GRID, POINT_CFN, ENTER_CFN, POINT_REPLAYS,
                  ENTER_REPLAYS, POINT_FIRST, OPEN_FIRST, DETAIL_READY, NEXT_TAB, PREV_TAB, RIGHT_TO_CFN, DISMISS_INBOX, D_TO_CFN };
typedef struct {
    enum RouteStep step;
    enum RouteInput candidate;
    int hits,expectedTab,rightAttempts,inboxClosed;
} Route;

static inline int meanRect(const Frame f,int x,int y,int w,int h){
    int sum=0;
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)sum+=f[j*320+i];
    return sum/(w*h);
}
static inline int activeTab(const Frame f){
    static const int x[]={27,78,125,173,220};
    if(patchScore(f,&replayHeading)<92 || patchScore(f,&leftTabKey)<77 ||
       patchScore(f,&rightTabKey)<77 || similarity(f,LIST)<82)return -1;
    int tab=-1;
    for(int i=0;i<5;i++){
        if(meanRect(f,x[i],13,19,4)<105)continue;
        if(tab>=0)return -1;
        tab=i;
    }
    return tab;
}
static inline enum RouteInput routeEvidence(enum RouteStep s,const Frame f){
    if(s==ROUTE_READY)return NO_INPUT;
    if(patchScore(f,&inboxHeader)>=85 && patchScore(f,&announcementTab)>=80 &&
       patchScore(f,&inboxBack)>=80)return DISMISS_INBOX;
    if(s==FIND_ENTRY && patchScore(f,&titleWord)>=90 &&
       meanRect(f,5,46,53,75)<35 && meanRect(f,255,46,53,75)<35)return TITLE_F;
    if(s<=WAIT_HOME && similarity(f,HOME)>=82 && patchScore(f,&tabHint)>=80)return OPEN_GRID;
    // The game may already show the grid while we are waiting for Home.
    if(s<=WAIT_CFN_TILE){
        int heading=similarity(f,MENU);
        // The selected tile reverses its icon contrast. Use two other tiles
        // as anchors, rather than matching the unselected Profile template.
        if(heading>=78 && (heading>=94 || patchScore(f,&shopIcon)>=78)){
            int profile=meanRect(f,44,48,30,30),cfn=meanRect(f,84,48,30,30);
            if(profile>145 && cfn<100 && patchScore(f,&cfnIdle)>=76 &&
               patchScore(f,&shopIcon)>=76)return RIGHT_TO_CFN;
            if(cfn>145 && profile<110 && patchScore(f,&cfnTile)>=82)return ENTER_CFN;
            if(s!=WAIT_CFN_TILE && profile<110 && cfn<110 &&
               patchScore(f,&gridIcon)>=78)return POINT_CFN;
        }
    }
    if((s==FIND_ENTRY || s==WAIT_NETWORK || s==WAIT_REPLAY_CARD) &&
        similarity(f,CFN)>=88 && patchScore(f,&replayCard)>=82){
        if(meanRect(f,181,136,26,8)>78 && meanRect(f,165,41,57,80)>72)return ENTER_REPLAYS;
        if(s!=WAIT_REPLAY_CARD)return POINT_REPLAYS;
    }
    if(s==FIND_ENTRY || s==WAIT_PERSONAL || s==WAIT_TAB || s==WAIT_FIRST){
        int tab=activeTab(f);
        if(tab>=0 && tab!=1 && s!=WAIT_FIRST)return tab==0?NEXT_TAB:PREV_TAB;
        if(tab==1 && patchScore(f,&mine)>=80 && meanRect(f,22,24,29,4)>150){
            int row=selectedRow(f);
            if(row==0)return OPEN_FIRST;
            if(row>0 && s!=WAIT_FIRST)return POINT_FIRST;
        }
    }
    if(s==WAIT_WATCH){
        static const Patch detail={33,21,20,9,ref_detail};
        if(patchScore(f,&detail)>=82 && similarity(f,WATCH)>=88)return DETAIL_READY;
    }
    return NO_INPUT;
}
static inline enum RouteInput routeStep(Route *r,const Frame f){
    enum RouteInput a=routeEvidence(r->step,f);
    if(a==RIGHT_TO_CFN && r->rightAttempts>=2)a=NO_INPUT;
    if(r->step==WAIT_TAB && a!=DISMISS_INBOX && activeTab(f)!=r->expectedTab)a=NO_INPUT;
    if(r->inboxClosed && (a==DISMISS_INBOX || a==TITLE_F))a=NO_INPUT;
    if(!a || r->candidate!=a){r->candidate=a;r->hits=0;}
    // Let the title animation finish before the single confirmation.
    // At 5 Hz require over two seconds of unchanged Profile selection
    // after settling before trying D. Any other frame resets the count.
    int required=a==TITLE_F?15:(a==RIGHT_TO_CFN && r->rightAttempts?12:3);
    if(!a || ++r->hits<required)return NO_INPUT;
    if(a==DISMISS_INBOX){
        *r=(Route){.step=FIND_ENTRY,.inboxClosed=1};
        return a;
    }
    static const enum RouteStep next[]={FIND_ENTRY,WAIT_HOME,WAIT_GRID,WAIT_CFN_TILE,
        WAIT_NETWORK,WAIT_REPLAY_CARD,WAIT_PERSONAL,WAIT_FIRST,WAIT_WATCH,ROUTE_READY,WAIT_TAB,WAIT_TAB};
    if(a==RIGHT_TO_CFN){
        // Both keys lead to the same wait. Never advance on key delivery.
        r->step=WAIT_CFN_TILE;
        r->hits=0;
        return ++r->rightAttempts==1?RIGHT_TO_CFN:D_TO_CFN;
    }
    if(a==NEXT_TAB || a==PREV_TAB)r->expectedTab=activeTab(f)+(a==NEXT_TAB?1:-1);
    r->step=next[a];r->hits=0;
    return a;
}
