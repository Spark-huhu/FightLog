#include "../src/flow.h"
#include "../mac/scan.h"
#include <stdio.h>
#include <assert.h>
static Frame frames[4450];static int scores[4450];
int main(){
    int n=fread(frames,PIX,4450,stdin);
    int at[STAGES];scanFlow(frames[0],n,at);
    for(int i=0;i<STAGES;i++)printf("%d: %.1f\n",i,at[i]*0.2);
    const int expected[]={208,248,255,279,321,357,390,397,923,962,999};
    assert(n>=1000);
    for(int i=0;i<STAGES;i++)assert(abs(at[i]-expected[i])<=2);
    scanFlow(frames[0],900,at);
    assert(at[REPLAY]<0 && at[BACK]<0);
    scanFlow(frames[920],n-920,at);
    assert(at[REPLAY]<0);
    scanFlow(frames[200],n-200,at);
    assert(at[REPLAY]==723 && at[BACK]==799);
    if(n>950)printf("legacy %.1f\n",scanEnd(frames[0],n,frames[950],scores)*0.2);
}
