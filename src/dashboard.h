#pragma once
#include <process.h>
#include "start.h"
#include "meter.h"
static AudioMeter levels;
static wchar_t sizeText[32]=L"— MB";
static ULONGLONG deadlineMs;
static int remaining;

// Only the UI thread touches HWND controls. The recorder posts immutable snapshots.
enum { UPDATE=WM_APP+1, UI_FINISHED, SINGLE=101, BATCH, MINUS_ONE, PLUS_ONE, SKIP_OLD, OPEN_FOLDER, AUTO_RUN, ACTION };
typedef struct {
    int saved,skipped,seconds;
    enum Lamp lamp;
    wchar_t label[128],note[512];
} Snapshot;
static Snapshot view={.label=L"等待录制",.note=L"全自动从 Steam 或主菜单开始。也可在「观看回放」高亮时按 F8。"};
static int active,uiFinished,batchMode,amount=5,skipOld=1,closing,wasHeld;
static HICON brand;
static HDC markDC;
static HBITMAP markBitmap;
static HGDIOBJ markOld;
static HFONT fonts[4];
static int dpi;
static const COLORREF bg=RGB(20,20,22),card=RGB(34,34,37),muted=RGB(177,177,184),
    ink=RGB(248,248,250),accent=RGB(255,102,38),alert=RGB(255,76,88);

static void enqueue(Snapshot *copy){
    copy->saved=completed;
    copy->skipped=session.skipped;
    if(!PostMessageW(dashboard,UPDATE,0,(LPARAM)copy))free(copy);
}
static void report(const char *format,...){
    char msg[1024];
    va_list ap;
    va_start(ap,format);
    vsnprintf(msg,sizeof msg,format,ap);
    va_end(ap);
    Snapshot *copy=calloc(1,sizeof *copy);
    if(!copy)return;
    char *start=msg+strspn(msg,"\r\n");
    start[strcspn(start,"\r\n")]=0;
    MultiByteToWideChar(CP_UTF8,0,start,-1,copy->note,512);
    enqueue(copy);
}
static void progress(enum Lamp lamp,const wchar_t *label,int seconds){
    Snapshot *copy=calloc(1,sizeof *copy);
    if(!copy)return;
    copy->lamp=lamp;
    copy->seconds=seconds;
    wcsncpy(copy->label,label,127);
    enqueue(copy);
}
static unsigned __stdcall recordTask(void *unused){
    (void)unused;
    int code=run();
    if(!code)progress(LAMP_DONE,completed?L"录制完成":L"全部跳过",-1);
    else if(code==2 && savedManual)progress(LAMP_DONE,L"已保存片段",-1);
    else if(code==2 && interrupt)progress(LAMP_IDLE,L"已停止",-1);
    else progress(LAMP_WARNING,L"异常或中断，请检查提示",-1);
    PostMessageW(dashboard,UI_FINISHED,0,0);
    return 0;
}
static int px(int n){return MulDiv(n,dpi,96);}
static void block(HDC dc,int x,int y,int w,int h,int radius,COLORREF color){
    HGDIOBJ pen=SelectObject(dc,GetStockObject(NULL_PEN));
    HGDIOBJ brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,color);
    RoundRect(dc,px(x),px(y),px(x+w),px(y+h),px(radius*2),px(radius*2));
    SelectObject(dc,brush);SelectObject(dc,pen);
}
static void caption(HDC dc,int x,int y,int w,int h,int font,COLORREF color,const wchar_t *text,UINT flags){
    RECT rect={px(x),px(y),px(x+w),px(y+h)};
    HFONT old=SelectObject(dc,fonts[font]);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&rect,flags|DT_NOPREFIX|DT_END_ELLIPSIS);
    SelectObject(dc,old);
}
#define CENTER_TEXT (DT_SINGLELINE|DT_CENTER|DT_VCENTER)
#define LEFT_TEXT (DT_SINGLELINE|DT_LEFT|DT_VCENTER)
// Cache the central fist only. The film sprockets stay outside the source crop.
static void loadMark(void){
    HICON icon=(HICON)LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(1),IMAGE_ICON,256,256,0);
    if(!icon)return;
    HDC screen=GetDC(NULL);
    markDC=CreateCompatibleDC(screen);
    markBitmap=CreateCompatibleBitmap(screen,256,256);
    ReleaseDC(NULL,screen);
    if(markDC && markBitmap){
        markOld=SelectObject(markDC,markBitmap);
        DrawIconEx(markDC,0,0,icon,256,256,0,NULL,DI_NORMAL);
    }
    DestroyIcon(icon);
}
static void paintDashboard(HDC dc){
    wchar_t buf[96];
    block(dc,0,0,466,616,0,bg);
    DrawIconEx(dc,px(24),px(22),brand,px(48),px(48),0,NULL,DI_NORMAL);
    caption(dc,84,20,265,28,2,ink,L"拳迹  FightLog",LEFT_TEXT);
    caption(dc,84,48,300,22,0,muted,L"街霸 6 自动回放录制助手",LEFT_TEXT);
    caption(dc,304,20,136,28,0,accent,L"by Spark",DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    caption(dc,304,48,136,22,0,muted,L"NVENC  H.264",DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    block(dc,24,89,416,190,16,card);
    if(markOld){
        BLENDFUNCTION faint={AC_SRC_OVER,0,19,0};
        int saved=SaveDC(dc);
        IntersectClipRect(dc,px(245),px(102),px(440),px(267));
        AlphaBlend(dc,px(282),px(96),px(205),px(183),markDC,43,52,167,149,faint);
        RestoreDC(dc,saved);
    }
    COLORREF color=view.lamp==LAMP_CAPTURING?alert:view.lamp==LAMP_DONE?RGB(70,220,146):
        view.lamp==LAMP_WARNING?RGB(255,202,65):muted;
    block(dc,44,111,11,11,6,color);
    caption(dc,63,103,230,26,1,color,view.lamp==LAMP_CAPTURING?L"REC":view.label,LEFT_TEXT);
    if(view.lamp==LAMP_CAPTURING)swprintf(buf,96,L"第 %d / %d 条",view.saved+view.skipped+1,total);
    else wcscpy(buf,L"1080p  /  60 FPS");
    caption(dc,279,103,141,26,0,muted,buf,DT_SINGLELINE|DT_RIGHT|DT_VCENTER);
    swprintf(buf,96,L"%02d:%02d:%02d",view.seconds/3600,view.seconds/60%60,view.seconds%60);
    caption(dc,24,132,416,73,3,ink,buf,CENTER_TEXT);
    int recording=view.lamp==LAMP_CAPTURING;
    for(int i=0;i<BAR_COUNT;i++){
        int level=recording?levels.bars[i]:0;
        int h=recording?3+level*2:(i%5?7:15);
        block(dc,54+i*6,216-h/2,3,h,1,level?accent:RGB(83,83,90));
    }
    if(recording && levels.quietTicks>=QUIET_TICKS)
        caption(dc,111,103,163,26,0,RGB(255,195,57),L"5 秒未检测到声音",LEFT_TEXT);
    caption(dc,150,234,164,28,0,muted,sizeText,CENTER_TEXT);
    swprintf(buf,96,L"新录 %d 场",view.saved);
    caption(dc,44,234,170,28,1,ink,buf,LEFT_TEXT);
    swprintf(buf,96,L"跳过 %d 场",view.skipped);
    caption(dc,260,234,160,28,1,muted,buf,DT_SINGLELINE|DT_VCENTER|DT_RIGHT);
    caption(dc,25,352,211,35,1,ink,L"检查条数（含跳过）",LEFT_TEXT);
    swprintf(buf,96,L"%d",batchMode?amount:1);
    caption(dc,328,352,74,35,2,ink,buf,CENTER_TEXT);
    caption(dc,25,398,256,36,1,ink,L"自动跳过已录回放",LEFT_TEXT);
    caption(dc,25,439,305,33,0,muted,folder,LEFT_TEXT);
    caption(dc,25,477,414,41,0,muted,view.note,DT_WORDBREAK);
    caption(dc,20,576,424,25,0,muted,L"仅游戏声音    ·    F10 保存并结束    ·    F12 紧急停止",CENTER_TEXT);
}
static void layoutButtons(void){
    for(int id=SINGLE;id<=ACTION;id++){
        HWND b=GetDlgItem(dashboard,id);
        int enabled=id==ACTION || (id==OPEN_FOLDER&&!active&&!deadlineMs) || (!active && !uiFinished && !deadlineMs &&
            (id!=MINUS_ONE || (batchMode && amount>1)) &&
            (id!=PLUS_ONE || (batchMode && amount<MAX_MATCHES)));
        EnableWindow(b,enabled);
        InvalidateRect(b,NULL,FALSE);
    }
    SetWindowTextW(GetDlgItem(dashboard,SKIP_OLD),skipOld?L"已开启":L"已关闭");
    SetWindowTextW(GetDlgItem(dashboard,ACTION),uiFinished?L"关闭":active?L"紧急停止   F12":deadlineMs?L"取消倒计时   F12":L"从详情开始（5 秒）");
    InvalidateRect(dashboard,NULL,FALSE);
}
static void paintButton(DRAWITEMSTRUCT *item){
    int id=item->CtlID;
    int selected=(id==AUTO_RUN&&!active&&!uiFinished&&!deadlineMs)||(id==SINGLE&&!batchMode)||(id==BATCH&&batchMode)||(id==SKIP_OLD&&skipOld);
    COLORREF fill=id==ACTION?(active?alert:accent):selected?RGB(73,43,31):card;
    COLORREF text=id==ACTION?bg:selected?accent:ink;
    if(item->itemState&ODS_SELECTED)fill=RGB(174,103,63);
    if((item->itemState&ODS_DISABLED)&&!selected)text=RGB(120,120,125);
    RECT r=item->rcItem;
    wchar_t label[64];
    GetWindowTextW(item->hwndItem,label,64);
    int w=MulDiv(r.right,96,dpi),h=MulDiv(r.bottom,96,dpi);
    SetDCBrushColor(item->hDC,bg);
    FillRect(item->hDC,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    block(item->hDC,0,0,w,h,9,fill);
    caption(item->hDC,0,0,w,h,1,text,label,CENTER_TEXT);
    if(item->itemState&ODS_FOCUS){InflateRect(&r,-4,-4);DrawFocusRect(item->hDC,&r);}
}
static void button(int id,const wchar_t *name,int x,int y,int w,int h){
    CreateWindowW(L"BUTTON",name,WS_VISIBLE|WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,
        px(x),px(y),px(w),px(h),dashboard,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static void cancelCountdown(void){
    deadlineMs=0;
    wcscpy(view.note,L"已取消。可在游戏回放详情按 F8 直接开始。");
    layoutButtons();
}
static void beginRecording(int fromSteam){
    deadlineMs=0;
    layoutButtons();
    target=GetForegroundWindow();
    targetPid=game(target);
    if(!fromSteam && !targetPid){
        wcscpy(view.note,L"请切回街霸 6，在回放详情高亮「观看回放」后按 F8。");
        InvalidateRect(dashboard,NULL,FALSE);
        return;
    }
    TaskPlan plan=planTask((Preferences){batchMode,amount,skipOld});
    total=plan.limit;
    session.allowRerecord=plan.allowRerecord;
    automatic=fromSteam;
    active=1;
    layoutButtons();
    uintptr_t worker=_beginthreadex(NULL,0,recordTask,NULL,0,NULL);
    if(worker)CloseHandle((HANDLE)worker);
    else {
        active=0;
        wcscpy(view.note,L"无法启动录制线程，请重试。");
        layoutButtons();
    }
}
static LRESULT CALLBACK dashboardProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT paint;
        HDC dc=BeginPaint(hwnd,&paint);
        HDC mem=CreateCompatibleDC(dc);
        HBITMAP bmp=CreateCompatibleBitmap(dc,px(466),px(616));
        HGDIOBJ old=SelectObject(mem,bmp);
        paintDashboard(mem);
        BitBlt(dc,0,0,px(464),px(614),mem,0,0,SRCCOPY);
        SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);
        EndPaint(hwnd,&paint);return 0;
    }
    case WM_DRAWITEM:paintButton((DRAWITEMSTRUCT*)lp);return TRUE;
    case WM_TIMER:{
        int held=down(VK_F8);
        if(!active&&!uiFinished){
            ULONGLONG now=GetTickCount64();
            enum StartAction request=startAction(deadlineMs,now,held&&!wasHeld,down(VK_F12));
            if(request==BEGIN_CAPTURE)beginRecording(0);
            else if(request==CANCEL_START && deadlineMs)cancelCountdown();
            else if(deadlineMs){
                int left=(int)((deadlineMs-now+999)/1000);
                if(left!=remaining){
                    remaining=left;
                    swprintf(view.note,512,L"%d 秒后检查画面，请切回街霸 6 并高亮「观看回放」。",left);
                    InvalidateRect(hwnd,NULL,FALSE);
                }
            }
        }
        wasHeld=held;
        if(active && down(VK_F12))InterlockedExchange(&interrupt,1);
        return 0;
    }
    case WM_COMMAND:
        if(LOWORD(wp)==AUTO_RUN){
            if(!active&&!uiFinished&&!deadlineMs)beginRecording(1);
        }else if(LOWORD(wp)==OPEN_FOLDER){
            if(active||deadlineMs)return 0;
            DWORD attrs=GetFileAttributesW(folder);
            if(attrs==INVALID_FILE_ATTRIBUTES || !(attrs&FILE_ATTRIBUTE_DIRECTORY) ||
               (INT_PTR)ShellExecuteW(hwnd,L"open",folder,NULL,NULL,SW_SHOWNORMAL)<=32){
                wcscpy(view.note,L"无法打开录像目录。请检查 E 盘，首次录制时会自动创建目录。");
                InvalidateRect(hwnd,NULL,FALSE);
            }
        }else if(LOWORD(wp)==ACTION){
            if(uiFinished)DestroyWindow(hwnd);
            else if(active)InterlockedExchange(&interrupt,1);
            else if(deadlineMs)cancelCountdown();
            else {
                remaining=0;
                deadlineMs=GetTickCount64()+5000;
                layoutButtons();
            }
        }else if(!active&&!uiFinished&&!deadlineMs){
            switch(LOWORD(wp)){
            case SINGLE:batchMode=0;break;
            case BATCH:batchMode=1;break;
            case PLUS_ONE:if(amount<MAX_MATCHES)amount++;break;
            case MINUS_ONE:if(amount>1)amount--;break;
            case SKIP_OLD:skipOld=!skipOld;break;
            }
            layoutButtons();
        }
        return 0;
    case UI_BYTES:
        sizeLabel(sizeText,(unsigned long long)lp,(int)wp);
        InvalidateRect(hwnd,NULL,FALSE);
        return 0;
    case UI_LEVEL:
        pushLevel(&levels,(int)wp);
        if(view.lamp==LAMP_CAPTURING && !IsIconic(hwnd)){
            RECT band={px(41),px(102),px(423),px(232)};
            InvalidateRect(hwnd,&band,FALSE);
        }
        return 0;
    case UPDATE:{
        Snapshot *s=(Snapshot*)lp;
        view.saved=s->saved;view.skipped=s->skipped;
        if(*s->label){
            wcscpy(view.label,s->label);
            view.lamp=s->lamp;
            if(s->lamp==LAMP_IDLE && s->seconds==0){
                ZeroMemory(&levels,sizeof levels);
                sizeLabel(sizeText,0,0);
            }
            if(s->seconds>=0)view.seconds=s->seconds;
            showLamp(view.lamp,view.label);
        }
        if(*s->note)wcscpy(view.note,s->note);
        free(s);
        InvalidateRect(hwnd,NULL,FALSE);return 0;
    }
    case UI_FINISHED:
        active=0;uiFinished=1;
        if(closing)DestroyWindow(hwnd);
        else layoutButtons();
        return 0;
    case WM_CLOSE:
        if(active){
            closing=1;
            InterlockedExchange(&interrupt,1);
            wcscpy(view.note,L"正在安全停止，收尾完成后将关闭窗口。");
            InvalidateRect(hwnd,NULL,FALSE);
        }else DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:closeLamp();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE prev,LPSTR args,int show){
    (void)prev;(void)args;
    HANDLE lock=CreateMutexW(NULL,FALSE,L"Local\\SF6SparkCapture");
    if(!lock||GetLastError()==ERROR_ALREADY_EXISTS){
        MessageBoxW(NULL,L"已有实例运行或锁不可用。",L"FightLog",MB_ICONWARNING);return 1;
    }
    SetProcessDPIAware();
    HDC screen=GetDC(NULL);
    dpi=GetDeviceCaps(screen,LOGPIXELSX);
    ReleaseDC(NULL,screen);
    int sizes[]={14,16,22,58};
    for(int i=0;i<4;i++)fonts[i]=CreateFontW(-px(sizes[i]),0,0,0,i?FW_SEMIBOLD:FW_NORMAL,
        0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,i==3?L"Consolas":L"Microsoft YaHei UI");
    brand=(HICON)LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,px(48),px(48),0);
    WNDCLASSW cls={0};
    cls.hInstance=instance;cls.hIcon=brand;cls.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));
    cls.lpfnWndProc=dashboardProc;cls.lpszClassName=L"FightLogRecorder";
    if(!RegisterClassW(&cls))return 1;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    RECT r={0,0,px(464),px(614)};
    AdjustWindowRect(&r,style,FALSE);
    dashboard=CreateWindowW(cls.lpszClassName,L"FightLog",style,CW_USEDEFAULT,CW_USEDEFAULT,
        r.right-r.left,r.bottom-r.top,NULL,NULL,instance,NULL);
    if(!dashboard)return 1;
    button(SINGLE,L"单场录制",24,298,204,40);
    button(BATCH,L"连续录制",236,298,204,40);
    button(MINUS_ONE,L"−",290,352,38,35);
    button(PLUS_ONE,L"+",402,352,38,35);
    button(SKIP_OLD,L"",350,398,90,36);
    button(OPEN_FOLDER,L"打开目录",350,439,90,33);
    button(AUTO_RUN,L"全自动启动",24,521,180,48);
    button(ACTION,L"",212,521,228,48);
    loadMark();
    initLamp(dashboard);
    layoutButtons();
    ShowWindow(dashboard,show);
    if(!SetTimer(dashboard,1,25,NULL)){DestroyWindow(dashboard);return 1;}
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){
        if(!IsDialogMessageW(dashboard,&m)){TranslateMessage(&m);DispatchMessageW(&m);}
    }
    for(int i=0;i<4;i++)DeleteObject(fonts[i]);
    if(markOld)SelectObject(markDC,markOld);
    if(markBitmap)DeleteObject(markBitmap);
    if(markDC)DeleteDC(markDC);
    if(brand)DestroyIcon(brand);
    CloseHandle(lock);
    return 0;
}
