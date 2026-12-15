#pragma once
#include "batch.h"

// The dashboard edits preferences. A running batch only uses its own copy.
typedef struct { int batch,count,skipOld; } Preferences;
typedef struct { int limit,allowRerecord; } TaskPlan;
static inline Preferences normalized(Preferences p){
    if(p.count<1 || p.count>MAX_MATCHES)p.count=5;
    p.batch=p.batch==1;
    p.skipOld=p.skipOld!=0;
    return p;
}
static inline TaskPlan planTask(Preferences p){
    p=normalized(p);
    return (TaskPlan){p.batch?p.count:1,!p.skipOld};
}
