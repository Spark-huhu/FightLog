#pragma once
#include <wchar.h>
static void recLabel(wchar_t label[64],int frames,int entry,int total){
    int seconds=(frames-1)/2; // preview stream delivers two frames per second
    swprintf(label,64,L"REC %02d:%02d:%02d  ·  第 %d / %d 条",
             seconds/3600,seconds/60%60,seconds%60,entry,total);
}
