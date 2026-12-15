#pragma once
// One shot: never start after a suspended or blocked UI resumes late.
enum StartAction { WAIT_START, CANCEL_START, BEGIN_CAPTURE };
static inline enum StartAction startAction(unsigned long long deadline,
        unsigned long long now,int f8Edge,int cancel){
    if(cancel)return CANCEL_START;
    if(f8Edge)return BEGIN_CAPTURE;
    if(!deadline || now<deadline)return WAIT_START;
    return now-deadline<500?BEGIN_CAPTURE:CANCEL_START;
}
