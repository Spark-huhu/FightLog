#include "../src/recovery.h"
#include "../src/diagnostics.h"
#include "../src/history.h"
#include <assert.h>
#include <stdio.h>

static Frame frames[1030],blank,detail,next;
static Session s;
static int held(Navigation *n,const Frame frame){
    assert(advanceMenu(n,frame)==IDLE);
    assert(advanceMenu(n,frame)==IDLE);
    return advanceMenu(n,frame);
}
static void delayedMenu(void){
    Recovery w=recoveryStart(1000,12000);
    assert(!extendWait(&w,12999));
    assert(!extendWait(&w,13000)); // no image
    w.lastFrame=10001;
    assert(!extendWait(&w,13000)); // frozen pipe
    w.lastFrame=12999;
    assert(extendWait(&w,13000) && w.deadline==21000);
    w.lastFrame=21000;
    assert(extendWait(&w,21000) && w.deadline==29000);
    w.lastFrame=29000;
    assert(!extendWait(&w,29000));
    w=recoveryStart(1000,45000);
    for(int t=1000;t<6000;t+=200)
        assert(!retryHover(&w,t,WAIT_CFN_TILE,frames[249]));
    for(int i=0;i<2;i++){
        int t=6000+i*6000;
        assert(!retryHover(&w,t,WAIT_CFN_TILE,frames[249]));
        assert(!retryHover(&w,t+200,WAIT_CFN_TILE,blank));
        assert(!retryHover(&w,t+400,WAIT_CFN_TILE,frames[249]));
        assert(!retryHover(&w,t+600,WAIT_CFN_TILE,frames[249]));
        assert(retryHover(&w,t+800,WAIT_CFN_TILE,frames[249])==POINT_CFN);
    }
    for(int t=19000;t<45000;t+=200)
        assert(!retryHover(&w,t,WAIT_CFN_TILE,frames[249]));
    w=recoveryStart(1000,45000);
    for(int t=7000;t<20000;t+=200){
        assert(!retryHover(&w,t,WAIT_NETWORK,frames[253]));
        assert(!retryHover(&w,t,WAIT_CFN_TILE,frames[253]));
        assert(!retryHover(&w,t,WAIT_CFN_TILE,frames[450]));
    }
    Route r={.step=WAIT_CFN_TILE};
    for(int i=0;i<2;i++)assert(!routeStep(&r,frames[253]));
    assert(routeStep(&r,frames[253])==ENTER_CFN);
}
static void checkBitmap(void){
    FILE *fp=tmpfile();
    assert(fp);
    Frame pattern={0};
    pattern[0]=113;pattern[PIX-1]=222;
    assert(writePreview(fp,pattern));
    assert(ftell(fp)==54+PIX*3);
    rewind(fp);
    assert(fgetc(fp)=='B' && fgetc(fp)=='M');
    assert(!fseek(fp,54+(PREVIEW_W-1)*3,SEEK_SET));
    for(int i=0;i<3;i++)assert(fgetc(fp)==222);
    assert(!fseek(fp,54+(PIX-PREVIEW_W)*3,SEEK_SET));
    for(int i=0;i<3;i++)assert(fgetc(fp)==113);
    fclose(fp);
}
static void simulateBatch(int count){
    memset(&s,0,sizeof s);
    s.allowRerecord=1;
    memcpy(next,frames[1020],PIX);
    for(int y=35;y<53;y++){
        memcpy(next+y*320,frames[1020]+(y+20)*320,320);
        memcpy(next+(y+20)*320,frames[1020]+y*320,320);
    }
    for(int match=0;match<count;match++){
        Navigation nav={.stage=match?CHECK_END:CHECK_DETAIL};
        if(match){
            assert(held(&nav,frames[950])==MOVE_DOWN);
            assert(held(&nav,frames[962])==PRESS_F);
            assert(held(&nav,frames[1020])==MOVE_DOWN);
            assert(held(&nav,frames[1020])==IDLE);
            assert(held(&nav,next)==PRESS_F);
        }
        memcpy(detail,frames[325],PIX);
        // Synthetic ID changes only. Reuse the same gameplay for each cycle.
        unsigned int seed=match+1;
        for(int k=0;k<72;k++){
            seed=1664525u*seed+1013904223u;
            detail[(23+k/18)*320+67+k%18]=(seed>>31)?202:28;
        }
        assert(held(&nav,detail)==NEXT_READY);
        char file[52];
        assert(decide(&s,count,detail,0,file)==RECORD_NEW);
        Lite state={0};
        int starts=0,ends=0;
        for(int tick=1;tick<260;tick++){
            const unsigned char *f=tick<=2?detail:frames[322+tick*5/2];
            int a=liteStep(&state,f,tick);
            if(a==START_REPLAY){assert(matchesKey(&s.seen[match],f));starts++;}
            if(a==END_REPLAY){ends++;break;}
        }
        assert(starts==1 && ends==1);
        s.visited++;
    }
    assert(s.visited==count && !s.skipped);
}
int main(void){
    assert(fread(frames,PIX,1030,stdin)==1030);
    checkBitmap();delayedMenu();
    simulateBatch(50);simulateBatch(50);
    puts("OK: BMP, timeout budgets, hover guard, 2 x 50 simulated matches");
}
