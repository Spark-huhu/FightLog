#include "../src/batch.h"
#include <assert.h>
#include <stdio.h>

static Frame replay,leave,list,detail,next,other,blank;
static void get(Frame f,int index){
    assert(fseek(stdin,index*PIX,SEEK_SET)==0);
    assert(fread(f,1,PIX,stdin)==PIX);
}
static int stable(Navigation *n,const Frame f){
    assert(advanceMenu(n,f)==IDLE);
    assert(advanceMenu(n,f)==IDLE);
    return advanceMenu(n,f);
}
int main(void){
    get(replay,950);get(leave,962);get(list,1020);get(detail,325);
    Navigation n={0};
    assert(selectedRow(list)==0 && selectedRow(detail)==-1);
    assert(stable(&n,list)==IDLE);
    assert(stable(&n,replay)==MOVE_DOWN);
    assert(stable(&n,replay)==IDLE);
    assert(stable(&n,leave)==PRESS_F);
    assert(stable(&n,blank)==IDLE);
    assert(stable(&n,list)==MOVE_DOWN);
    assert(stable(&n,list)==IDLE);
    assert(!listChanged(&n,list));
    // Synthetic second selection and new ID; original recording covers one match only.
    memcpy(next,list,PIX);
    for(int y=35;y<53;y++){
        memcpy(next+y*320,list+(y+20)*320,320);
        memcpy(next+(y+20)*320,list+y*320,320);
    }
    assert(selectedRow(next)==1);
    assert(stable(&n,next)==PRESS_F);
    assert(stable(&n,detail)==NEXT_READY);
    assert(stable(&n,detail)==IDLE);
    ReplayID seen;
    assert(readID(&seen,detail) && knownID(&seen,1,detail));
    get(other,323);assert(knownID(&seen,1,other));
    memcpy(other,detail,PIX);
    for(int y=24;y<=26;y++)for(int x=67;x<86;x++)other[y*320+x]=x%2?215:25;
    assert(!knownID(&seen,1,other));
    ReplayID empty;assert(!readID(&empty,blank));
    Navigation scroll={0};
    scroll.stage=CHECK_LIST;
    assert(stable(&scroll,list)==MOVE_DOWN);
    memcpy(other,list,PIX);
    for(int y=55;y<155;y++)memset(other+y*320+252,75,46);
    assert(selectedRow(other)==0 && listChanged(&scroll,other));
    assert(stable(&scroll,other)==PRESS_F);
    // Run two recognition cycles with fresh counters. Use the same gameplay
    // for the second cycle, changing only the synthetic ID on the details page.
    for(int pass=0;pass<2;pass++){
        Lite cycle={0};int starts=0,stops=0;
        for(int i=322;i<958;i+=3){
            get(other,i);
            if(pass && i<=325){
                for(int y=24;y<=26;y++)for(int x=67;x<86;x++)other[y*320+x]=x%2?215:25;
            }
            int action=liteStep(&cycle,other,(i-322)/3+1);
            if(action==START_REPLAY){
                assert(knownID(&seen,1,other)==!pass);
                starts++;
            }
            if(action==END_REPLAY){stops++;break;}
        }
        assert(starts==1 && stops==1);
    }
    puts("Menu actions, unchanged selection, ID checks: OK");
}
