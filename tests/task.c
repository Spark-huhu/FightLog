#include "../src/task.h"
#include <assert.h>
int main(void){
    Preferences settings={0,8,1};
    TaskPlan first=planTask(settings);
    assert(first.limit==1 && !first.allowRerecord);
    settings.batch=1;
    settings.skipOld=0;
    TaskPlan second=planTask(settings);
    assert(second.limit==8 && second.allowRerecord);
    assert(first.limit==1 && !first.allowRerecord);
    for(int n=1;n<=99;n++){
        settings.count=n;
        assert(planTask(settings).limit==n);
    }
    settings.count=100;
    assert(planTask(settings).limit==5);
    settings.count=-1;
    assert(planTask(settings).limit==5);
}
