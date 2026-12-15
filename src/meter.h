#pragma once
#include <string.h>
#include <wchar.h>

enum { BAR_COUNT=60, QUIET_TICKS=50 };
typedef struct {
    unsigned char bars[BAR_COUNT];
    int quietTicks;
} AudioMeter;

// One peak per 100 ms. A logarithmic scale keeps quieter passages visible.
static inline void pushLevel(AudioMeter *m,int amplitude){
    int level=0;
    if(amplitude>=16){
        m->quietTicks=0;
        for(;amplitude>=16;amplitude/=2)level++;
    }else if(m->quietTicks<QUIET_TICKS)m->quietTicks++;
    memmove(m->bars,m->bars+1,BAR_COUNT-1);
    m->bars[BAR_COUNT-1]=(unsigned char)level;
}
static inline void sizeLabel(wchar_t buf[32],unsigned long long bytes,int final){
    if(!bytes)wcscpy(buf,L"— MB");
    else swprintf(buf,32,L"%ls %.1f MB",final?L"MP4":L"视频",bytes/1000000.0);
}
