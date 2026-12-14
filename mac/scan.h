#include "../src/match.h"

// Mirror the video side of src/main.c. Frame indexes returned to Swift are zero-based.
static inline int scanEnd(const unsigned char *frames, int count, const unsigned char *ref, int *scores) {
    Watch watch={0};
    int ready=0, stop=-1;
    for(int i=0;i<count;i++){
        const unsigned char *live=frames+(size_t)i*PIX;
        scores[i]=score(ref,live);
        if(stop!=-1)continue;
        if(i+1>=4450){stop=-3;continue;}
        if(!ready){
            if(i+1>60){stop=-2;continue;}
            if(i+1<6 || score(live,live)<0)continue;
            ready=1;
        }
        if(finished(&watch,scores[i],i+1))stop=i;
    }
    return ready?stop:-2;
}
#include "../src/flow.h"
