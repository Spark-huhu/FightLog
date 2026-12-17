#pragma once
#include "match.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>

// Standard 24-bit bottom-up BMP. Each 320-pixel line is already DWORD aligned.
static inline int writePreview(FILE *fp,const Frame f){
    unsigned char header[54]={'B','M'};
    uint32_t size=54+3*PIX;
    for(int i=0;i<4;i++)header[2+i]=(unsigned char)(size>>(8*i));
    header[10]=54;header[14]=40;
    header[18]=PREVIEW_W&255;header[19]=PREVIEW_W>>8;
    header[22]=PREVIEW_H;header[26]=1;header[28]=24;
    if(fwrite(header,1,sizeof header,fp)!=sizeof header)return 0;
    for(int y=PREVIEW_H-1;y>=0;y--){
        unsigned char row[PREVIEW_W*3];
        for(int x=0;x<PREVIEW_W;x++)memset(row+x*3,f[y*PREVIEW_W+x],3);
        if(fwrite(row,1,sizeof row,fp)!=sizeof row)return 0;
    }
    return 1;
}

#ifdef _WIN32
static FILE *traceFile;
static char traceDir[96];
static Frame lastPreview;
static ULONGLONG frameTime,traceStart;
static void traceEvent(const char *fmt,...){
    if(!traceFile)return;
    fprintf(traceFile,"%llu ms  ",(unsigned long long)(GetTickCount64()-traceStart));
    va_list args;
    va_start(args,fmt);
    vfprintf(traceFile,fmt,args);
    va_end(args);
    fputc('\n',traceFile);
    fflush(traceFile);
}
static void traceBegin(void){
    SYSTEMTIME t;
    GetLocalTime(&t);
    traceStart=GetTickCount64();
    CreateDirectoryA("FightLog-diagnostics",NULL);
    snprintf(traceDir,sizeof traceDir,"FightLog-diagnostics\\%04d%02d%02d-%02d%02d%02d-%03d-%lu",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,(unsigned long)GetCurrentProcessId());
    if(!CreateDirectoryA(traceDir,NULL))return;
    char name[128];
    snprintf(name,sizeof name,"%s\\session.log",traceDir);
    traceFile=fopen(name,"wb");
    traceEvent("FightLog %s  preview=320x180",SF6_VERSION);
}
static void rememberPreview(const Frame f){
    memcpy(lastPreview,f,PIX);
    frameTime=GetTickCount64();
}
static void traceImage(const char *kind){
    if(!traceFile)return;
    if(!frameTime){traceEvent("%s: no complete game frame",kind);return;}
    char name[160];
    snprintf(name,sizeof name,"%s\\%s.bmp",traceDir,kind);
    FILE *fp=fopen(name,"wb");
    int ok=fp && writePreview(fp,lastPreview);
    if(fp && fclose(fp))ok=0;
    traceEvent("image=%s.bmp saved=%d frame_age_ms=%llu",kind,ok,
        (unsigned long long)(GetTickCount64()-frameTime));
}
static void traceEnd(void){
    if(traceFile)fclose(traceFile);
    traceFile=NULL;
}
#endif
