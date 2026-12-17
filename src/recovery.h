#pragma once
#include "route.h"

// The original deadline is shared by all hover attempts in one step.
typedef struct {
    unsigned long long deadline,hoverAfter,lastFrame;
    int extensions,hoverAttempts,hits;
    enum RouteInput candidate;
} Recovery;

static inline Recovery recoveryStart(unsigned long long now,int limit){
    return (Recovery){.deadline=now+limit,.hoverAfter=now+5000};
}
static inline int extendWait(Recovery *w,unsigned long long now){
    if(now<w->deadline || w->extensions>=2 || !w->lastFrame ||
       now-w->lastFrame>2000 || now-w->deadline>2000)return 0;
    w->extensions++;
    w->hits=0;
    w->deadline=now+8000;
    return 1;
}
// Restrict retries to pointer movement. Never replay a key or change route stage.
static inline enum RouteInput retryHover(Recovery *w,unsigned long long now,
                                         enum RouteStep step,const Frame f){
    if(now<w->hoverAfter || now>=w->deadline || w->hoverAttempts>=2)return NO_INPUT;
    enum RouteInput a=NO_INPUT;
    if(step==WAIT_CFN_TILE){
        enum RouteInput seen=routeEvidence(WAIT_GRID,f);
        if(seen==RIGHT_TO_CFN || seen==POINT_CFN)a=POINT_CFN;
    }else if(step==WAIT_REPLAY_CARD && routeEvidence(WAIT_NETWORK,f)==POINT_REPLAYS)
        a=POINT_REPLAYS;
    else if(step==WAIT_FIRST && routeEvidence(WAIT_PERSONAL,f)==POINT_FIRST)
        a=POINT_FIRST;
    if(!a || a!=w->candidate){w->candidate=a;w->hits=0;}
    if(!a || ++w->hits<3)return NO_INPUT;
    w->hits=0;
    w->hoverAttempts++;
    w->hoverAfter=now+5000;
    return a;
}
