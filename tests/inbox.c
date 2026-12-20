// Input: 320x180 gray inbox screenshot, then the private 5 Hz menu fixture.
#include "../src/route.h"
#include <assert.h>
#include <stdio.h>
static Frame inbox,home,grid,blank,partial;
static void sample(Frame f,int i){
    assert(!fseek(stdin,(long)(i+1)*PIX,SEEK_SET));
    assert(fread(f,1,PIX,stdin)==PIX);
}
static enum RouteInput stable(Route *r,const Frame f){
    assert(!routeStep(r,f));
    assert(!routeStep(r,f));
    return routeStep(r,f);
}
int main(void){
    sample(inbox,-1);sample(home,230);sample(grid,250);
    Route r={.step=WAIT_HOME};
    assert(!routeStep(&r,inbox));
    assert(!routeStep(&r,blank));
    enum RouteInput close=stable(&r,inbox);
    assert(close==DISMISS_INBOX);
    for(int i=0;i<50;i++)assert(!routeStep(&r,inbox));
    assert(stable(&r,home)==OPEN_GRID);
    assert(stable(&r,grid)==POINT_CFN);
    r=(Route){0};
    assert(stable(&r,inbox)==close);
    assert(stable(&r,grid)==POINT_CFN);
    memcpy(partial,inbox,PIX);
    memset(partial+165*320,0,15*320);
    r=(Route){0};
    assert(!stable(&r,partial));
    for(int stage=FIND_ENTRY;stage<=WAIT_WATCH;stage++){
        r=(Route){.step=stage};
        assert(stable(&r,inbox)==DISMISS_INBOX);
        assert(!stable(&r,inbox));
    }
    for(int i=0;i<1030;i++){
        sample(partial,i);
        assert(routeEvidence(FIND_ENTRY,partial)!=DISMISS_INBOX);
    }
    puts("Inbox: stable detection, single exit, home/grid recovery and missing footer OK");
}
