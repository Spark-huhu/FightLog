#include "../src/route.h"
#include <stdio.h>
#include <assert.h>
static Frame f,blank;
static void sample(int i){
    assert(!fseek(stdin,i*PIX,SEEK_SET));
    assert(fread(f,1,PIX,stdin)==PIX);
}
static void expect(Route *r,int i,enum RouteInput expected){
    sample(i);
    enum RouteInput actual=routeEvidence(r->step,f);
    if(actual!=expected)fprintf(stderr,"Frame %d, stage %d: expected %d, got %d\n",i,r->step,expected,actual);
    assert(routeStep(r,f)==NO_INPUT);
    assert(routeStep(r,blank)==NO_INPUT);
    assert(routeStep(r,f)==NO_INPUT && routeStep(r,f)==NO_INPUT);
    if(expected==TITLE_F)for(int j=2;j<15-1;j++)assert(!routeStep(r,f));
    assert(routeStep(r,f)==expected);
    for(int j=0;j<10;j++)assert(routeStep(r,f)==NO_INPUT);
}
// Reproduce the keyboard default by reversing only the Profile tile in the
// user's menu frame. The source clip instead has the mouse between tiles.
static void profileStart(enum RouteStep initial){
    Route r={.step=initial};
    sample(249);
    for(int y=47;y<81;y++)for(int x=43;x<77;x++)f[y*320+x]=255-f[y*320+x];
    assert(patchScore(f,&gridIcon)<78);
    assert(routeStep(&r,f)==NO_INPUT && routeStep(&r,f)==NO_INPUT);
    assert(routeStep(&r,f)==RIGHT_TO_CFN);
    assert(r.step==WAIT_CFN_TILE);
    for(int j=0;j<11;j++)assert(!routeStep(&r,f));
    assert(!routeStep(&r,blank));
    for(int j=0;j<11;j++)assert(!routeStep(&r,f));
    assert(routeStep(&r,f)==D_TO_CFN);
    assert(r.rightAttempts==2);
    for(int j=0;j<50;j++)assert(routeStep(&r,f)==NO_INPUT);
    sample(250);
    for(int j=0;j<10;j++)assert(routeStep(&r,f)==NO_INPUT);
    expect(&r,253,ENTER_CFN);
    assert(r.step==WAIT_NETWORK);
    expect(&r,257,POINT_REPLAYS);
}
int main(void){
    profileStart(FIND_ENTRY);
    profileStart(WAIT_HOME);
    profileStart(WAIT_GRID);
    profileStart(WAIT_CFN_TILE);
    sample(249);
    for(int y=47;y<81;y++)memset(f+y*320+43,190,34);
    for(int y=93;y<109;y++)memset(f+y*320+90,0,20);
    assert(routeEvidence(WAIT_GRID,f)==NO_INPUT);
    rewind(stdin);
    while(fread(f,1,PIX,stdin)==PIX)
        assert(routeEvidence(WAIT_GRID,f)!=RIGHT_TO_CFN);
    puts("Profile simulation OK: Right then D only on sustained Profile, no blind confirm");
    Route r={0};
    expect(&r,104,TITLE_F);
    expect(&r,230,OPEN_GRID);
    expect(&r,250,POINT_CFN);
    expect(&r,253,ENTER_CFN);
    expect(&r,257,POINT_REPLAYS);
    expect(&r,263,ENTER_REPLAYS);
    expect(&r,300,OPEN_FIRST);
    expect(&r,325,DETAIL_READY);
    assert(r.step==ROUTE_READY);
    for(int i=390;i<920;i++){
        sample(i);
        assert(routeEvidence(FIND_ENTRY,f)==NO_INPUT);
    }
    sample(300);
    for(int y=22;y<31;y++)memset(f+y*320+20,0,40);
    assert(routeEvidence(WAIT_PERSONAL,f)==NO_INPUT);
    // Simulate the adjacent tabs from the real row layout. A stuck tab must
    // never cause a second keypress without a verified transition.
    for(int tab=0;tab<=2;tab+=2){
        sample(300);
        int x=tab==0?27:125;
        for(int y=13;y<17;y++){
            for(int i=78;i<97;i++)f[y*320+i] /= 2;
            memset(f+y*320+x,170,19);
        }
        Route other={.step=WAIT_PERSONAL};
        assert(activeTab(f)==tab);
        for(int j=0;j<2;j++)assert(!routeStep(&other,f));
        assert(routeStep(&other,f)==(tab==0?NEXT_TAB:PREV_TAB));
        for(int j=0;j<8;j++)assert(!routeStep(&other,f));
        expect(&other,300,OPEN_FIRST);
    }
    r=(Route){0};
    sample(325);
    for(int i=0;i<20;i++)assert(routeStep(&r,f)==NO_INPUT);
    assert(r.step==FIND_ENTRY);
    // Replay the entire clip. The human hovered very briefly, so hold the
    // two transient selection frames to model a stationary mouse at 5 Hz.
    Route timeline={0};
    enum RouteInput sequence[]={TITLE_F,OPEN_GRID,POINT_CFN,ENTER_CFN,POINT_REPLAYS,
        ENTER_REPLAYS,OPEN_FIRST,DETAIL_READY};
    int next=0,ignore=0;
    rewind(stdin);
    for(int i=0;fread(f,1,PIX,stdin)==PIX;i++){
        int copies=(i==253 || i==257)?6:1;
        for(int j=0;j<copies;j++){
            if(ignore){ignore--;continue;}
            enum RouteInput a=routeStep(&timeline,f);
            if(!a)continue;
            assert(next<8 && sequence[next++]==a);
            ignore=1;
        }
    }
    assert(next==8 && timeline.step==ROUTE_READY);
    puts("Route OK: held selections, transitions, wrong tab, match frames, direct detail blocked");
}
