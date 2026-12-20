#include "version.h"
#include "history.h"
#include <stdarg.h>
#include "audio.h"
#include <wchar.h>
#include <shlobj.h>
#include "timer.h"
#include "status.h"
#include "task.h"
#include "diagnostics.h"
#include "recovery.h"
#include "controls.h"

static const wchar_t folder[]=L"E:\\游戏录制\\SF6";
static wchar_t ff[MAX_PATH],path[MAX_PATH],cmd[4096],base[128],vid[160],raw[160],out[160],temp[160];
static Frame live;
static Session session;
static int total=1,completed,savedManual;
static HWND batchWindow;
static HANDLE input,output,child;
static volatile LONG interrupt;
static HWND dashboard,target;
static DWORD targetPid;
enum { UI_LEVEL=WM_APP+10, UI_BYTES };
static void publishSize(const wchar_t *name,int final){
    // Query written bytes without opening the file for reading or blocking FFmpeg.
    HANDLE h=CreateFileW(name,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    LARGE_INTEGER bytes={0};
    if(h!=INVALID_HANDLE_VALUE){
        if(!GetFileSizeEx(h,&bytes))bytes.QuadPart=0;
        CloseHandle(h);
    }
    PostMessageW(dashboard,UI_BYTES,final,(LPARAM)bytes.QuadPart);
}
static void report(const char *format,...);
static void progress(enum Lamp lamp,const wchar_t *label,int seconds);
static int down(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
static int stop(void){
    if(down(VK_F12))InterlockedExchange(&interrupt,1);
    return interrupt!=0;
}
static int fail(const char *s){report("\n%s\n",s);return 1;}
static DWORD game(HWND hwnd){
    DWORD pid=0;
    GetWindowThreadProcessId(hwnd,&pid);
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!p)return 0;
    DWORD n=MAX_PATH;
    BOOL ok=QueryFullProcessImageNameW(p,0,path,&n);
    CloseHandle(p);
    if(!ok)return 0;
    wchar_t *name=wcsrchr(path,L'\\');
    return name && !_wcsicmp(name+1,L"StreetFighter6.exe")?pid:0;
}
static int launch(int record){
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
    HANDLE log=CreateFileW(L"ffmpeg.log",FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                          &sa,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(log==INVALID_HANDLE_VALUE)return 0;
    STARTUPINFOW s={0};s.cb=sizeof(s);s.dwFlags=STARTF_USESTDHANDLES;
    s.hStdError=log;s.hStdOutput=log;s.hStdInput=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
    if(record){
        CloseHandle(s.hStdInput);
        if(!CreatePipe(&s.hStdInput,&input,&sa,0)||!CreatePipe(&output,&s.hStdOutput,&sa,PIX*3))return 0;
        if(!SetHandleInformation(input,HANDLE_FLAG_INHERIT,0)||!SetHandleInformation(output,HANDLE_FLAG_INHERIT,0))return 0;
    }
    PROCESS_INFORMATION pi={0};
    BOOL ok=CreateProcessW(ff,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&s,&pi);
    CloseHandle(s.hStdInput);CloseHandle(log);
    if(record)CloseHandle(s.hStdOutput);
    if(!ok)return 0;
    child=pi.hProcess;CloseHandle(pi.hThread);return 1;
}
static int waitChild(DWORD limit){
    ULONGLONG t=GetTickCount64();
    while(WaitForSingleObject(child,10)==WAIT_TIMEOUT){
        // Never interrupt MP4 finalization, but latch requests to cancel the next match.
        if(stop() || down(VK_F10) || (batchWindow && GetForegroundWindow()!=batchWindow))
            InterlockedExchange(&interrupt,1);
        if(output){
            DWORD n=0,got;
            if(PeekNamedPipe(output,NULL,0,NULL,&n,NULL)&&n)
                ReadFile(output,live,n>PIX?PIX:n,&got,NULL);
        }
        if(GetTickCount64()-t>limit){
            TerminateProcess(child,2);WaitForSingleObject(child,2000);break;
        }
    }
    DWORD code=1;GetExitCodeProcess(child,&code);CloseHandle(child);
    if(output){CloseHandle(output);output=NULL;}
    return code==0;
}
static int sendMenuKey(HWND hwnd,DWORD pid,enum MenuKey key){
    if(key==NO_KEY)return 0;
    const KeySpec *spec=&menuKeys[key];
    if(stop()||GetForegroundWindow()!=hwnd||game(hwnd)!=pid||
       down(VK_CONTROL)||down(VK_MENU)||down(VK_SHIFT)||down('F')||down(VK_TAB)||down('Q')||down('E')||down(VK_DOWN)||down(VK_RIGHT)||down('D')||down('A')||down('W')||down('S')||down(VK_ESCAPE)||down(VK_F10)){
        traceEvent("key=%s blocked by focus, stop or held key",spec->name);return 0;
    }
    INPUT k={0};k.type=INPUT_KEYBOARD;k.ki.wScan=spec->scan;
    k.ki.dwFlags=KEYEVENTF_SCANCODE;
    if(spec->extended)k.ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
    if(SendInput(1,&k,sizeof(k))!=1){
        traceEvent("key=%s keydown failed",spec->name);return 0;
    }
    Sleep(65);k.ki.dwFlags|=KEYEVENTF_KEYUP;
    int released=SendInput(1,&k,sizeof(k))==1;
    traceEvent("key=%s down=1 up=%d",spec->name,released);
    return released;
}
#include "launcher.h"
static int prepareMatch(HWND hwnd,DWORD pid,int stage);
static int recordOne(HWND hwnd,DWORD pid);
static int run(void){
    GetModuleFileNameW(NULL,ff,MAX_PATH);
    wchar_t *tail=wcsrchr(ff,L'\\');
    if(!tail || tail-ff>MAX_PATH-14)return fail("程序路径过长。");
    wcscpy(tail+1,L"ffmpeg.exe");
    if(GetFileAttributesW(ff)==INVALID_FILE_ATTRIBUTES &&
       !SearchPathW(NULL,L"ffmpeg.exe",NULL,MAX_PATH,ff,NULL))
        return fail("找不到 ffmpeg.exe，请放到助手旁或加入 PATH。");
    SHCreateDirectoryExW(NULL,folder,NULL);
    if(!SetCurrentDirectoryW(folder))return fail("无法访问 E:\\游戏录制\\SF6");
    traceBegin();
    if(!traceFile)report("诊断日志无法创建，继续尝试录制。");
    traceEvent("limit=%d skip_old=%d",total,!session.allowRerecord);
    if(!awaitGame())return 2;
    HWND hwnd=target;
    DWORD pid=targetPid;
    batchWindow=hwnd;
    int code=0,atList=0;
    while(session.visited<total){
        if(stop()||GetForegroundWindow()!=hwnd||game(hwnd)!=pid){code=2;break;}
        traceEvent("entry=%d/%d",session.visited+1,total);
        progress(LAMP_IDLE,L"检查回放",0);
        int status=prepareMatch(hwnd,pid,session.visited?CHECK_END:CHECK_DETAIL);
        if(!status){code=2;break;}
        if(status==2){atList=1;break;}
        if(!completed){
            HRESULT hr=openAudio(pid);
            if(FAILED(hr)){report("进程音频初始化失败 0x%08lx。\n",(unsigned long)hr);code=1;break;}
        }else if(FAILED(IAudioClient_Reset(cb.client))){code=fail("音频重置失败。");break;}
        if(stop()){code=2;break;}
        code=recordOne(hwnd,pid);
        if(code)break;
        completed++;
        session.visited++;
    }

    // Runs ending with a duplicate finish inside prepareMatch. A saved match
    // still needs to leave playback, without opening an extra row.
    if(!code && completed && session.visited==total && !atList){
        progress(LAMP_IDLE,L"返回回放列表",0);
        if(stop() || GetForegroundWindow()!=hwnd || game(hwnd)!=pid ||
           prepareMatch(hwnd,pid,CHECK_END)!=2)code=2;
    }
    return code;
}
static int recordOne(HWND hwnd,DWORD pid){
    written=0;peak=windowPeak=0;
    SYSTEMTIME t;GetLocalTime(&t);
    swprintf(base,128,L"SF6_Spark_%04d%02d%02d_%02d%02d%02d_%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
    swprintf(vid,160,L"%ls.video.mkv",base);swprintf(raw,160,L"%ls.pcm",base);
    swprintf(temp,160,L"%ls.part.mp4",base);
    swprintf(cmd,4096,L"ffmpeg -hide_banner -loglevel warning -nostats -n -filter_complex "
        L"\"gfxcapture=hwnd=%llu:capture_cursor=0:max_framerate=60:width=1920:height=1080:resize_mode=scale_aspect,"
        L"setpts=PTS-STARTPTS,fps=60,split=2[v][s];[s]select='not(mod(n,30))',hwdownload,format=bgra,scale=320:180,format=gray[p]\" "
        L"-map [v] -c:v h264_nvenc -preset p4 -rc vbr -b:v 12M -maxrate:v 18M -bufsize:v 24M -g 120 -bf 0 -rc-lookahead 0 -t 900 %ls "
        L"-map [p] -fps_mode passthrough -c:v rawvideo -threads 1 -flush_packets 1 -f rawvideo pipe:1",
        (unsigned long long)(UINT_PTR)hwnd,vid);
    pcm=_wfopen(raw,L"wb");
    if(!pcm)return fail("不能写入录制目录。");
    origin=clock100ns();
    if(FAILED(IAudioClient_Start(cb.client))||!launch(1)){fclose(pcm);return fail("启动采集失败。");}
    DWORD pos=0;int frames=0,ready=0,aborted=0,error=0,manual=0;
    Lite state={0};ULONGLONG last=GetTickCount64();
    LONGLONG offset=0;

    ULONGLONG meterAt=GetTickCount64();
    report("正在启动 NVENC，等待画面和游戏声音……");
    for(;;){
        if(stop() || (batchWindow && GetForegroundWindow()!=hwnd)){aborted=1;break;}
        if(down(VK_F10)){manual=1;break;}
        if(!drain()){report("游戏音频读取失败。");error=1;break;}
        if(WaitForSingleObject(child,0)!=WAIT_TIMEOUT){report("FFmpeg 提前退出。");error=1;break;}
        if(GetTickCount64()-last>12000){report("超过 12 秒未收到完整预览帧。");error=1;break;}
        ULONGLONG now=GetTickCount64();
        if(now-meterAt>=100){
            PostMessageW(dashboard,UI_LEVEL,windowPeak,0);
            meterAt=now;windowPeak=0;
        }
        DWORD available=0,got=0;
        if(!PeekNamedPipe(output,NULL,0,NULL,&available,NULL)){error=1;break;}
        if(!available){WaitForSingleObject(audioEvent,5);continue;}
        if(!ReadFile(output,live+pos,min(available,PIX-pos),&got,NULL)){error=1;break;}
        pos+=got;if(pos<PIX)continue;
        last=GetTickCount64();pos=0;frames++;
        rememberPreview(live);
        // Bound startup latency by the earliest observed delivery relative to video PTS.
        LONGLONG delay=clock100ns()-origin-(frames-1)*5000000LL;
        if(frames==1 || (frames<=12 && delay>=0 && delay<offset))offset=delay;
        if(frames>=1780){traceImage("limit");manual=1;report("已达到录制上限。");break;}
        if(!ready && (GetForegroundWindow()!=hwnd||game(hwnd)!=pid)){
            report("启动前已切出游戏，已取消自动操作。");error=1;break;
        }
        int action=liteStep(&state,live,frames);
        if(action!=WAIT_FRAME || frames%10==0)
            traceEvent("capture frame=%d action=%d hud=%d peak=%d",frames,action,state.playing,peak);
        if(action==START_REPLAY){
            if(!matchesKey(&session.seen[session.visited],live)){
                report("详情与查重时不一致，取消播放。");error=1;break;
            }
            if(available>PIX || !sendMenuKey(hwnd,pid,CONFIRM_KEY)){report("未发送确认键，请重试。");error=1;break;}
            ready=1;report("已按 F，正在录制。");
        }
        if(!ready && frames>=12){report("未识别高亮的「观看回放」，未发送按键。");error=1;break;}
        if(frames>=50 && peak<16){error=1;report("未检测到游戏声音。");break;}
        if(action==END_REPLAY){report("已识别结束菜单。");break;}
        if(frames%2 || action==START_REPLAY){
            wchar_t label[64];
            recLabel(label,frames,session.visited+1,total);
            publishSize(vid,0);
            progress(LAMP_CAPTURING,label,(frames-1)/2);
            report("%s",!ready?"等待开始":state.playing>1?"等待结束菜单":"等待回放数据栏");
        }
    }
    progress(error?LAMP_WARNING:LAMP_IDLE,error?L"采集异常":L"正在收尾",-1);
    DWORD sent;WriteFile(input,"q\n",2,&sent,NULL);CloseHandle(input);
    IAudioClient_Stop(cb.client);
    if(!drain())error=1;
    if(fclose(pcm))error=1;
    int closed=waitChild(12000);
    if(!ready && closed){
        DeleteFileW(vid);DeleteFileW(raw);
        return 2;
    }
    if(!closed||!ready||peak<16||error)
        return fail("采集异常或无声，已保留临时文件。请检查 ffmpeg.log。");
    swprintf(out,160,L"%ls%ls.mp4",base,aborted?L"_中止":manual?L"_手动":L"");
    report("\n正在封装 MP4，估计音频起点 %.3f 秒……\n",offset/1e7);
    swprintf(cmd,4096,L"ffmpeg -hide_banner -loglevel warning -nostats -nostdin -n -i %ls "
        L"-f s16le -ar 48000 -ac 2 -ss %.6f -i %ls -map 0:v:0 -map 1:a:0 -c:v copy "
        L"-af apad -shortest -c:a aac -b:a 192k -movflags +faststart %ls",vid,offset/1e7,raw,temp);
    if(!launch(0)||!waitChild(120000)||!MoveFileW(temp,out))return fail("封装失败，已保留临时文件及 ffmpeg.log。");
    DeleteFileW(vid);DeleteFileW(raw);
    publishSize(out,1);
    char file[512];WideCharToMultiByte(CP_UTF8,0,out,-1,file,sizeof(file),NULL,NULL);
    report("已保存 E:\\游戏录制\\SF6\\%s\n",file);
    if(aborted||manual){savedManual=manual;return 2;}
    if(!rememberMovie(file,&session.seen[session.visited])){
        report("录像已保存，但查重记录写入失败。下次可能重复录制。");
        completed++;session.visited++;
        return 1;
    }
    return 0;
}

static int prepareMatch(HWND hwnd,DWORD pid,int stage){
    // Only a 5 Hz preview between matches. No encoder or audio capture here.
    swprintf(cmd,4096,L"ffmpeg -hide_banner -loglevel warning -nostats -filter_complex "
        L"\"gfxcapture=hwnd=%llu:capture_cursor=0:max_framerate=5:width=1920:height=1080:resize_mode=scale_aspect,"
        L"fps=5,hwdownload,format=bgra,scale=320:180,format=gray[p]\" "
        L"-map [p] -fps_mode passthrough -c:v rawvideo -threads 1 -flush_packets 1 -f rawvideo pipe:1",
        (unsigned long long)(UINT_PTR)hwnd);
    frameTime=0; // do not attribute the previous replay to a missing menu frame
    if(!launch(1)){report("无法启动菜单画面采集。");return 0;}
    int navigating=!session.visited;
    Route route={0};
    if(navigating){
        progress(LAMP_IDLE,routeLabels[0],0);
        report("请保持游戏前台，勿操作鼠标键盘。如出现登录或更新提示，请按 F12 停止。");
    }
    Navigation nav={.stage=(enum NavStage)stage,.returnOnly=session.visited>=total};
    const char *steps[]={"重新播放","结束回放","回放列表","下一行","下一场详情","完成"};
    DWORD pos=0;
    ULONGLONG settle=0,logAt=0;
    Recovery wait=recoveryStart(GetTickCount64(),navigating?150000:12000);
    int ok=0,pendingBack=0;
    while(!stop() && !down(VK_F10) && GetForegroundWindow()==hwnd){
        ULONGLONG now=GetTickCount64();
        if(now>=wait.deadline){
            if(extendWait(&wait,now)){
                nav.stable=route.hits=0;
                traceImage("retry");
                report("正在重新识别菜单（%d/2），再等待 8 秒。",wait.extensions);
                continue;
            }
            traceEvent("timeout route=%d nav=%d extensions=%d",navigating?(int)route.step:-1,nav.stage,wait.extensions);
            if(navigating && route.step==WAIT_GRID)report("未识别综合菜单，请检查简体中文和 16:9 画面。");
            else if(navigating && route.step==WAIT_CFN_TILE)report(route.rightAttempts?
                "未确认 CFN 高亮，未按 F。请查看本次 session.log。":
                "鼠标定位后未确认 CFN 高亮，未按 F。");
            else if(navigating && route.step==WAIT_NETWORK)report("CFN 已高亮并按 F，但未识别到 CFN 页面。");
            else if(navigating)report("菜单识别超时（步骤 %d），请检查语言、画面比例或弹窗。",route.step);
            else report("等待「%s」超时。",steps[nav.stage]);
            break;
        }
        DWORD n=0,got=0;
        if(!PeekNamedPipe(output,NULL,0,NULL,&n,NULL)){
            traceEvent("preview pipe failed: %lu",(unsigned long)GetLastError());break;
        }
        if(!n){Sleep(15);continue;}
        if(!ReadFile(output,live+pos,min(n,PIX-pos),&got,NULL)||!got)break;
        pos+=got;
        if(pos!=PIX)continue;
        pos=0;
        if(n>got || GetTickCount64()<settle){
            nav.stable=route.hits=wait.hits=0;
            if(n>got){route.confirmPending=0;nav.retryDown=0;}
            continue;
        }
        if(wait.lastFrame && now-wait.lastFrame>1000){
            nav.stable=route.hits=wait.hits=0;
            route.confirmPending=0;nav.retryDown=0;
        }
        if(game(hwnd)!=pid)break;
        rememberPreview(live);
        wait.lastFrame=now;
        if(now>=logAt){
            logAt=now+1000;
            if(navigating){
                char stageName[128]={0};
                WideCharToMultiByte(CP_UTF8,0,routeLabels[route.step],-1,stageName,sizeof stageName,NULL,NULL);
                traceEvent("route=%s hits=%d menu=%d profile_light=%d cfn_light=%d cfn_logo=%d shop=%d network=%d cfn_idle=%d right_attempts=%d cfn_label=%d card=%d tab=%d row=%d",
                    stageName,route.hits,similarity(live,MENU),meanRect(live,44,48,30,30),
                    meanRect(live,84,48,30,30),patchScore(live,&cfnTile),patchScore(live,&shopIcon),similarity(live,CFN),
                    patchScore(live,&cfnIdle),route.rightAttempts,patchScore(live,&cfnLabel),
                    selectedCard(live),activeTab(live),selectedRow(live));
            }else traceEvent("wait=%s hits=%d row=%d",steps[nav.stage],nav.stable,selectedRow(live));
        }
        if(navigating){
            enum RouteInput a=routeStep(&route,live);
            if(route.candidate && !a && route.hits==1)
                traceEvent("candidate=%d awaiting stable frames",route.candidate);
            if(!a){
                enum RouteInput hover=retryHover(&wait,now,route.step,live);
                if(hover){
                    traceImage("retry");
                    report("重新定位菜单选项（%d/2）。",wait.hoverAttempts);
                    if(!repeatPoint(hwnd,pid,hover,wait.hoverAttempts)){
                        report("菜单定位重试失败，已停止。");break;
                    }
                    settle=GetTickCount64()+300;
                }
                continue;
            }
            traceEvent("recognized action=%d next_step=%d",a,route.step);
            logAt=0;
            if(a==DETAIL_READY){
                navigating=0;
                wait=recoveryStart(GetTickCount64(),12000);
            }else{
                if(!applyRoute(hwnd,pid,a)){
                    report("菜单定位失败。请保持游戏前台，使用 16:9 无边框窗口。");
                    break;
                }
                settle=GetTickCount64()+300;
                wait=recoveryStart(settle,a==TITLE_F?150000:45000);
            }
            if(a==DISMISS_INBOX)report("已识别收件箱公告，按一次 Esc 后重新识别菜单。");
            if(a==D_TO_CFN)report(route.rightAttempts==1?"已发送 D，等待 CFN 高亮。":"仍在「资料」，已重试一次 D，等待 CFN 高亮。");
            if(a==ENTER_CFN)report(route.confirmPending?"已确认 CFN 高亮，按 F 进入。":"CFN 仍高亮，已重试一次 F。");
            if(a==CARD_RIGHT || a==CARD_LEFT)
                report("CFN 第 %d 项，已按 %s，等待选中精彩回放。",route.fromCard,menuKeys[routeKey(a)].name);
            if(a==ENTER_REPLAYS)report("已确认精彩回放高亮，按 F 进入。");
            progress(LAMP_IDLE,routeLabels[route.step],0);
            continue;
        }
        enum NavAction action=advanceMenu(&nav,live);
        if(action==IDLE)continue;
        if(action==LIST_READY){report("已返回回放列表。");ok=2;break;}
        enum MenuKey key=navKey(action);
        if(action==NEXT_READY){
            char file[52];
            if(!pendingBack)report("\n检查第 %d / %d 条。\n",session.visited+1,total);
            enum Decision decision=decide(&session,total,live,pendingBack,file);
            traceEvent("decision=%d visited=%d skipped=%d",decision,session.visited,session.skipped);
            if(decision==BAD_IMAGE){report("ID 或时间模糊，或详情已经改变。");break;}
            if(decision==LOOPED){report("列表回到本轮已检查的回放，停止以防循环。");break;}
            if(decision==IO_ERROR){report("无法读取 SF6-history.dat。");break;}
            if(decision==RECORD_NEW){ok=1;break;}
            if(decision==GO_BACK){
                key=BACK_KEY;pendingBack=0;nav.stage=CHECK_LIST;
            }else{
                progress(LAMP_IDLE,L"跳过重复回放",0);
                report("已录过，跳过 %s\n",file);
                if(decision==ALL_DONE)nav.returnOnly=1;
                pendingBack=1;
                nav.stage=CHECK_DETAIL;
                settle=GetTickCount64()+200;
                wait=recoveryStart(settle,10000);
                continue;
            }
        }
        if(!sendMenuKey(hwnd,pid,key)){report("菜单按键发送失败，已停止。");break;}
        report("已按 %s，等待「%s」…\n",menuKeys[key].name,steps[nav.stage]);
        settle=GetTickCount64()+300;
        wait=recoveryStart(settle,nav.stage==CHECK_LIST?35000:10000);
    }
    DWORD sent;WriteFile(input,"q\n",2,&sent,NULL);CloseHandle(input);
    int closed=waitChild(6000);
    int focused=GetForegroundWindow()==hwnd;
    if(!focused)report("游戏失去前台焦点，菜单操作已停止。");
    traceEvent("menu result=%d closed=%d focused=%d stop=%d",ok,closed,focused,stop());
    return closed && !stop() && focused ? ok : 0;
}


#include "dashboard.h"
