#pragma once
#define COBJMACROS
#include <windows.h>
#include <audioclient.h>
#include <stdio.h>

// ABI of ActivateAudioInterfaceAsync, including SDKs missing process loopback.
typedef struct Completion Completion;
typedef struct Operation Operation;
typedef struct {
    HRESULT (WINAPI *query)(Operation*,REFIID,void**);
    ULONG (WINAPI *add)(Operation*);
    ULONG (WINAPI *release)(Operation*);
    HRESULT (WINAPI *result)(Operation*,HRESULT*,IUnknown**);
} OperationTable;
struct Operation { OperationTable *v; };
typedef struct {
    HRESULT (WINAPI *query)(Completion*,REFIID,void**);
    ULONG (WINAPI *add)(Completion*);
    ULONG (WINAPI *release)(Completion*);
    HRESULT (WINAPI *complete)(Completion*,Operation*);
} CompletionTable;
struct Completion { CompletionTable *v; HANDLE ready; HRESULT status; IAudioClient *client; };
static const GUID clientID={0x1cb9ad4c,0xdbfa,0x4c32,{0xb1,0x78,0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID captureID={0xc8adbd64,0xe71e,0x48a0,{0xa4,0xde,0x18,0x5c,0x39,0x5c,0xd3,0x17}};
static const GUID handlerID={0x41d949ab,0x9862,0x444a,{0x80,0xf6,0xc2,0x61,0x33,0x4d,0xa5,0xeb}};
static const GUID agileID={0x94ea2b94,0xe9cc,0x49e0,{0xc0,0xff,0xee,0x64,0xca,0x8f,0x5b,0x90}};
static const GUID unknownID={0,0,0,{0xc0,0,0,0,0,0,0,0x46}};
static HRESULT WINAPI query(Completion *c,REFIID id,void **out){
    *out=NULL;
    if(!IsEqualGUID(id,&handlerID)&&!IsEqualGUID(id,&agileID)&&!IsEqualGUID(id,&unknownID))return E_NOINTERFACE;
    *out=c;return S_OK;
}
static ULONG WINAPI keep(Completion *c){(void)c;return 1;} // static lifetime
static HRESULT WINAPI complete(Completion *c,Operation *op){
    IUnknown *obj=NULL;
    HRESULT result=E_FAIL, hr=op->v->result(op,&result,&obj);
    if(SUCCEEDED(hr))hr=result;
    if(SUCCEEDED(hr))hr=IUnknown_QueryInterface(obj,&clientID,(void**)&c->client);
    if(obj) IUnknown_Release(obj);
    c->status=hr;
    SetEvent(c->ready);
    return S_OK;
}
static CompletionTable table={query,keep,keep,complete};
static Completion cb={&table,NULL,E_FAIL,NULL};
typedef HRESULT (WINAPI *ActivateFn)(LPCWSTR,REFIID,PROPVARIANT*,Completion*,Operation**);
static IAudioCaptureClient *capture;
static HANDLE audioEvent;
static HRESULT openAudio(DWORD pid){
    HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    if(FAILED(hr))return hr;
    HMODULE dll=LoadLibraryExW(L"mmdevapi.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    ActivateFn activate=dll?(ActivateFn)(void*)GetProcAddress(dll,"ActivateAudioInterfaceAsync"):NULL;
    if(!activate)return E_NOTIMPL;
    static DWORD params[3]={1,0,0}; // PROCESS_LOOPBACK, target, INCLUDE_TARGET_PROCESS_TREE
    params[1]=pid;
    static PROPVARIANT p;
    p.vt=VT_BLOB;p.blob.cbSize=sizeof(params);p.blob.pBlobData=(BYTE*)params;
    cb.ready=CreateEventW(NULL,FALSE,FALSE,NULL);
    audioEvent=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!cb.ready||!audioEvent)return E_FAIL;
    Operation *op=NULL;
    hr=activate(L"VAD\\Process_Loopback",&clientID,&p,&cb,&op);
    if(FAILED(hr))return hr;
    DWORD wait=WaitForSingleObject(cb.ready,8000);
    op->v->release(op);
    if(wait!=WAIT_OBJECT_0)return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if(FAILED(cb.status))return cb.status;
    WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
    hr=IAudioClient_Initialize(cb.client,AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK|AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM,
        200000,0,&fmt,NULL);
    if(FAILED(hr))return hr;
    hr=IAudioClient_SetEventHandle(cb.client,audioEvent);
    if(FAILED(hr))return hr;
    return IAudioClient_GetService(cb.client,&captureID,(void**)&capture);
}
static LONGLONG clock100ns(void){
    LARGE_INTEGER q,f;QueryPerformanceCounter(&q);QueryPerformanceFrequency(&f);
    return (q.QuadPart/f.QuadPart)*10000000+(q.QuadPart%f.QuadPart)*10000000/f.QuadPart;
}
static FILE *pcm;
static LONGLONG origin,written;
static int peak,windowPeak;
static int drain(void){
    static BYTE zero[19200];
    for(;;){
        UINT32 n=0;DWORD flags;BYTE *buf;UINT64 stamp=0;
        HRESULT hr=IAudioCaptureClient_GetBuffer(capture,&buf,&n,&flags,NULL,&stamp);
        if(hr==AUDCLNT_S_BUFFER_EMPTY)return 1;
        if(FAILED(hr))return 0;
        LONGLONG now=clock100ns();
        if((flags&AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR)||stamp==0||
           llabs((LONGLONG)stamp-now)>10000000)stamp=now-n*10000000LL/48000;
        LONGLONG gap=((LONGLONG)stamp-origin)*48000/10000000-written;
        while(gap>240){
            int count=gap>4800?4800:(int)gap;
            if(fwrite(zero,4,count,pcm)!=(size_t)count)return 0;
            written+=count;gap-=count;
        }
        if(flags&AUDCLNT_BUFFERFLAGS_SILENT){
            for(UINT32 i=0;i<n;i+=4800){
                UINT32 count=n-i>4800?4800:n-i;
                if(fwrite(zero,4,count,pcm)!=count)return 0;
            }
        }else{
            for(UINT32 i=0;i<2*n;i++){
                int s=abs(((short*)buf)[i]);if(s>peak)peak=s;
                if(s>windowPeak)windowPeak=s;
            }
            if(fwrite(buf,4,n,pcm)!=n)return 0;
        }
        written+=n;
        if(FAILED(IAudioCaptureClient_ReleaseBuffer(capture,n)))return 0;
    }
}
