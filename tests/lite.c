#include "../src/lite.h"
#include <stdio.h>
#include <assert.h>
int main(void){
    Lite state={0},unarmed={0};
    Frame f;
    int count=0,start=-1,end=-1;
    while(fread(f,1,PIX,stdin)==PIX){
        int action=liteStep(&state,f,count);
        if(count>=140)assert(liteStep(&unarmed,f,count)==WAIT_FRAME);
        if(action==START_REPLAY){assert(start<0);start=count;}
        if(action==END_REPLAY){end=count;break;}
        count++;
    }
    printf("start %.1f, HUD %.1f, stop %.1f\n",start/2.,state.playing/2.,end/2.);
    assert(start>=129 && start<=132 && state.playing>=158 && end>=371 && end<=374);
}
