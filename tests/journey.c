// Input: 5 Hz, 320x180 gray. Use the private calibration clip at multiple scales.
// Game state changes only after the expected input, never just on a timer.
#include "../src/controls.h"
#include "../src/history.h"
#include <assert.h>
#include <stdio.h>

static Frame frames[1030],profile,selected,blank;
static void reverseTile(Frame f,int left){
    for(int y=47;y<81;y++)for(int x=left;x<left+34;x++)
        f[y*320+x]=255-f[y*320+x];
}
static void grid(void){
    memcpy(profile,frames[249],PIX);
    reverseTile(profile,43);
    memcpy(selected,frames[249],PIX);
    reverseTile(selected,83);
    printf("CFN logo scores: animated=%d, reversed=%d\n",
        patchScore(frames[253],&cfnTile),patchScore(selected,&cfnTile));
    assert(routeEvidence(WAIT_CFN_TILE,frames[253])==ENTER_CFN);
    assert(routeEvidence(WAIT_CFN_TILE,selected)==ENTER_CFN);
    assert(routeEvidence(WAIT_CFN_TILE,profile)==D_TO_CFN);
    Frame wrong;
    memcpy(wrong,selected,PIX);
    for(int y=70;y<76;y++)memset(wrong+y*320+94,195,10);
    assert(routeEvidence(WAIT_CFN_TILE,wrong)==ENTER_CFN);
    reverseTile(wrong,43);
    assert(routeEvidence(WAIT_CFN_TILE,wrong)==NO_INPUT);
    memcpy(wrong,selected,PIX);
    for(int y=47;y<81;y++)memset(wrong+y*320+83,195,34);
    assert(routeEvidence(WAIT_CFN_TILE,wrong)==NO_INPUT);
    reverseTile(wrong,83);
    reverseTile(wrong,123);
    assert(routeEvidence(WAIT_CFN_TILE,wrong)==NO_INPUT);
}
static void input(enum MenuKey key,const char *name){
    assert(key!=NO_KEY && !strcmp(menuKeys[key].name,name));
}
static void step(Route *r,const Frame f,const char *key){
    int required=r->step==FIND_ENTRY && !strcmp(key,"F")?15:3;
    for(int i=1;i<required;i++)assert(routeStep(r,f)==NO_INPUT);
    enum RouteInput a=routeStep(r,f);
    if(!a)fprintf(stderr,"Missing %s at step %d\n",key,r->step);
    input(routeKey(a),key);
}
static enum NavAction hold(Navigation *n,const Frame f){
    assert(advanceMenu(n,f)==IDLE && advanceMenu(n,f)==IDLE);
    return advanceMenu(n,f);
}
static void guards(void){
    Route r={.step=WAIT_CFN_TILE};
    step(&r,selected,"F");
    for(int i=0;i<15;i++)assert(!routeStep(&r,selected));
    input(routeKey(routeStep(&r,selected)),"F");
    for(int i=0;i<60;i++)assert(!routeStep(&r,selected));
    r=(Route){.step=WAIT_CFN_TILE};
    step(&r,selected,"F");
    assert(!routeStep(&r,blank));
    for(int i=0;i<60;i++)assert(!routeStep(&r,selected));

    Frame both;
    memcpy(both,frames[257],PIX);
    for(int y=41;y<121;y++)memset(both+y*320+92,120,57);
    assert(!selectedCard(both));
    memcpy(both,frames[257],PIX);
    for(int y=41;y<121;y++){
        memset(both+y*320+21,24,57);
        memset(both+y*320+234,110,57);
    }
    step(&r,both,"A");
    for(int i=0;i<30;i++)assert(!routeStep(&r,both));
    for(int i=390;i<920;i++){
        assert(!cfnSelected(frames[i]) && !selectedCard(frames[i]));
        assert(!routeEvidence(FIND_ENTRY,frames[i]));
    }
    Navigation n={.stage=CHECK_END};
    input(navKey(hold(&n,frames[950])),"S");
    for(int i=0;i<11;i++)assert(advanceMenu(&n,frames[950])==IDLE);
    input(navKey(advanceMenu(&n,frames[950])),"Down");
    for(int i=0;i<30;i++)assert(advanceMenu(&n,frames[950])==IDLE);
    input(navKey(hold(&n,frames[962])),"F");
    input(navKey(hold(&n,frames[1020])),"S");
    for(int i=0;i<11;i++)assert(advanceMenu(&n,frames[1020])==IDLE);
    input(navKey(advanceMenu(&n,frames[1020])),"Down");
    for(int i=0;i<30;i++)assert(advanceMenu(&n,frames[1020])==IDLE);
}
static void navigate(void){
    Route r={0};
    step(&r,frames[104],"F");
    step(&r,frames[230],"Tab");
    step(&r,profile,"D");
    step(&r,selected,"F");
    // No hover events. Simulate a slow change between two rightward moves.
    step(&r,frames[257],"D");
    for(int i=0;i<20;i++)assert(!routeStep(&r,frames[257]));
    step(&r,frames[258],"D");
    for(int i=0;i<6;i++)assert(!routeStep(&r,frames[257]));
    step(&r,frames[263],"F");
    for(int i=0;i<25;i++)assert(!routeStep(&r,frames[263]));
    step(&r,frames[300],"F");
    assert(!routeStep(&r,frames[325]) && !routeStep(&r,frames[325]));
    assert(routeStep(&r,frames[325])==DETAIL_READY);
    assert(r.step==ROUTE_READY);
}
static void batch(void){
    Frame next,detail;
    memcpy(next,frames[1020],PIX);
    for(int y=35;y<53;y++){
        memcpy(next+y*320,frames[1020]+(y+20)*320,320);
        memcpy(next+(y+20)*320,frames[1020]+y*320,320);
    }
    Route row={.step=WAIT_PERSONAL};
    step(&row,next,"W");
    for(int i=0;i<12;i++)assert(!routeStep(&row,next));
    step(&row,frames[1020],"F");

    static Session s;
    s.allowRerecord=1;
    Navigation n={.stage=CHECK_DETAIL};
    for(int i=0;i<2;i++){
        memcpy(detail,frames[325],PIX);
        // Only one real match is available. Change the second ID and row.
        if(i)for(int y=24;y<=26;y++)for(int x=67;x<86;x++)detail[y*320+x]=x%2?215:25;
        assert(hold(&n,detail)==NEXT_READY);
        char file[52];
        assert(decide(&s,2,detail,0,file)==RECORD_NEW);
        Lite l={0};int starts=0,ends=0;
        for(int tick=1;tick<=260;tick++){
            const unsigned char *f=tick<=2?detail:frames[322+tick*5/2];
            int a=liteStep(&l,f,tick);
            if(a==START_REPLAY){assert(matchesKey(&s.seen[i],f));starts++;}
            if(a==END_REPLAY){ends++;break;}
        }
        assert(starts==1 && ends==1 && l.playing>1);
        s.visited++;
        n=(Navigation){.stage=CHECK_END,.returnOnly=s.visited==2};
        input(navKey(hold(&n,frames[950])),"S");
        input(navKey(hold(&n,frames[962])),"F");
        if(!i){
            input(navKey(hold(&n,frames[1020])),"S");
            assert(hold(&n,frames[1020])==IDLE);
            input(navKey(hold(&n,next)),"F");
        }else{
            assert(hold(&n,next)==LIST_READY);
            assert(n.stage==FINISHED && hold(&n,next)==IDLE);
        }
    }
}
int main(void){
    assert(fread(frames,PIX,1030,stdin)==1030);
    grid();guards();navigate();batch();
    puts("OK: CFN, keyboard cards, watch, two simulated matches, final list, stale and ambiguous frames");
}
