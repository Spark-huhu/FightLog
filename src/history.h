#pragma once
#include "batch.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>

#define HISTORY_FILE "SF6-history.dat"
typedef struct {
    ReplayID id;
    unsigned char date[36*8];
} MatchKey;
static inline int captureKey(MatchKey *key,const Frame f){
    if(!readID(&key->id,f))return 0;
    int ink=0;
    for(int y=0;y<8;y++){
        memcpy(key->date+y*36,f+(17+y)*320+211,36);
        for(int x=0;x<36;x++)ink+=key->date[y*36+x]>75;
    }
    return ink>=12 && ink<155;
}
static inline int matchesKey(const MatchKey *key,const Frame f){
    Patch id={65,22,24,8,key->id.data};
    Patch date={211,17,36,8,key->date};
    return patchScore(f,&id)>=99 && patchScore(f,&date)>=97;
}

// Local, append-only records. Only auto-generated ASCII basenames are accepted.
typedef struct {
    char magic[4];
    char file[52];
    uint64_t bytes;
    MatchKey key;
    uint32_t checksum;
    uint32_t reserved;
} Entry;
_Static_assert(sizeof(Entry)==552,"unexpected history layout");
static inline uint32_t entryHash(const Entry *e){
    uint32_t h=2166136261u;
    const unsigned char *data=(const unsigned char*)e;
    for(size_t i=0;i<offsetof(Entry,checksum);i++)h=(h^data[i])*16777619u;
    return h;
}
static inline int autoName(const char *s){
    if(strncmp(s,"SF6_Spark_",10)!=0 || strlen(s)!=33 || strcmp(s+29,".mp4"))return 0;
    for(int i=10;i<29;i++){
        if(i==18||i==25){if(s[i]!='_')return 0;}
        else if(s[i]<'0'||s[i]>'9')return 0;
    }
    return 1;
}
static inline uint64_t movieSize(const char *s){
#ifdef _WIN32
    struct _stat64 st;
    if(_stat64(s,&st)!=0 || !(st.st_mode&_S_IFREG))return 0;
#else
    struct stat st;
    if(stat(s,&st)!=0 || !S_ISREG(st.st_mode))return 0;
#endif
    return st.st_size>0?(uint64_t)st.st_size:0;
}
static inline int rememberMovie(const char *file,const MatchKey *key){
    if(!autoName(file))return 0;
    Entry e={0};
    e.bytes=movieSize(file);
    if(!e.bytes)return 0;
    memcpy(e.magic,"SF61",4);
    strcpy(e.file,file);
    e.key=*key;
    e.checksum=entryHash(&e);
    FILE *fp=fopen(HISTORY_FILE,"ab");
    if(!fp)return 0;
    int ok=fseek(fp,0,SEEK_END)==0;
    long pos=ftell(fp);
    if(pos<0)ok=0;
    // Align past any partial record left by a crash. Never rewrite old records.
    while(ok && pos%(long)sizeof(e)){ok=fputc(0,fp)!=EOF;pos++;}
    if(ok)ok=fwrite(&e,1,sizeof(e),fp)==sizeof(e);
    return fclose(fp)==0 && ok;
}
// -1 means I/O failure, 0 means no intact local match, 1 means skip.
static inline int findMovie(const Frame f,char file[52]){
    FILE *fp=fopen(HISTORY_FILE,"rb");
    if(!fp)return errno==ENOENT?0:-1;
    Entry e;
    int found=0;
    while(fread(&e,1,sizeof(e),fp)==sizeof(e)){
        if(memcmp(e.magic,"SF61",4)||e.checksum!=entryHash(&e)||e.file[51]||
           !autoName(e.file)||!e.bytes)continue;
        if(matchesKey(&e.key,f) && movieSize(e.file)==e.bytes){
            strcpy(file,e.file);found=1;break;
        }
    }
    if(ferror(fp))found=-1;
    fclose(fp);
    return found;
}

typedef struct {
    MatchKey seen[MAX_MATCHES];
    int visited,skipped,allowRerecord;
} Session;
enum Decision { BAD_IMAGE, LOOPED, IO_ERROR, RECORD_NEW, VERIFY_BACK, ALL_DONE, GO_BACK };
static inline enum Decision decide(Session *s,int limit,const Frame f,int verify,char file[52]){
    if(verify){
        if(!s->visited || !matchesKey(&s->seen[s->visited-1],f))return BAD_IMAGE;
        return GO_BACK;
    }
    if(s->visited>=limit || limit>MAX_MATCHES)return ALL_DONE;
    if(!captureKey(&s->seen[s->visited],f))return BAD_IMAGE;
    for(int i=0;i<s->visited;i++)if(matchesKey(&s->seen[i],f))return LOOPED;
    if(s->allowRerecord)return RECORD_NEW;
    int found=findMovie(f,file);
    if(found<0)return IO_ERROR;
    if(!found)return RECORD_NEW;
    s->visited++;s->skipped++;
    return s->visited==limit ? ALL_DONE : VERIFY_BACK;
}
