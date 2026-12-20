#pragma once
#include "route.h"

// Windows launcher and input adapter. Only the foreground game may receive input.
static BOOL CALLBACK findGameWindow(HWND hwnd,LPARAM param){
    if(IsWindowVisible(hwnd) && game(hwnd)){
        *(HWND*)param=hwnd;
        return FALSE;
    }
    return TRUE;
}
static int startSteamGame(void){
    const wchar_t *steam=L"D:\\GAME\\steam.exe";
    if(GetFileAttributesW(steam)!=INVALID_FILE_ATTRIBUTES)
        return (INT_PTR)ShellExecuteW(NULL,L"open",steam,L"-applaunch 1364780",L"D:\\GAME",SW_SHOWNORMAL)>32;
    return (INT_PTR)ShellExecuteW(NULL,L"open",L"steam://rungameid/1364780",NULL,NULL,SW_SHOWNORMAL)>32;
}
static int awaitGame(void){
    if(stop())return 0;
    HWND existing=NULL;
    EnumWindows(findGameWindow,(LPARAM)&existing);
    if(existing){
        if(IsIconic(existing))ShowWindowAsync(existing,SW_RESTORE);
        SetForegroundWindow(existing);
    }else{
        progress(LAMP_IDLE,L"启动 Steam 与街霸 6",0);
        if(stop() || !startSteamGame()){
            report("启动失败，请检查 Steam 安装路径及登录状态。");
            return 0;
        }
    }
    report("等待游戏进入前台。请完成 Steam 登录，F12 可取消。");
    ULONGLONG until=GetTickCount64()+180000,stable=0;
    HWND last=NULL;
    while(!stop() && GetTickCount64()<until){
        HWND hwnd=GetForegroundWindow();
        DWORD pid=game(hwnd);
        RECT r;
        if(pid && !IsIconic(hwnd) && GetClientRect(hwnd,&r) && r.right>=640 && r.bottom>=360){
            if(last!=hwnd){last=hwnd;stable=GetTickCount64();}
            if(GetTickCount64()-stable>=1200){
                traceEvent("game client=%ldx%ld existing=%d",r.right,r.bottom,existing!=NULL);
                target=hwnd;targetPid=pid;return 1;
            }
        }else last=NULL;
        Sleep(50);
    }
    if(!stop())report("等待游戏前台超时。请检查 Steam 或游戏启动提示。");
    return 0;
}
static int pointAt(HWND hwnd,DWORD pid,int x,int y){
    RECT r;
    if(!GetClientRect(hwnd,&r) || r.right<640 || abs(r.right*9-r.bottom*16)>r.right/4)return 0;
    POINT pt={MulDiv(x,r.right,320),MulDiv(y,r.bottom,180)};
    if(!ClientToScreen(hwnd,&pt) || GetAncestor(WindowFromPoint(pt),GA_ROOT)!=hwnd)return 0;
    if(stop() || down(VK_F10) || down(VK_LBUTTON) || down(VK_RBUTTON) ||
       GetForegroundWindow()!=hwnd || game(hwnd)!=pid)return 0;
    int moved=SetCursorPos(pt.x,pt.y);
    traceEvent("hover preview=(%d,%d) moved=%d",x,y,moved);
    return moved;
}
// Vary the location slightly inside the same tile so a stationary pointer
// generates another movement event. No click and no repeated key.
static int repeatPoint(HWND hwnd,DWORD pid,enum RouteInput a,int attempt){
    int offset=attempt==1?-4:4;
    switch(a){
    case POINT_CFN:return pointAt(hwnd,pid,103+offset,69);
    case POINT_REPLAYS:return pointAt(hwnd,pid,196+offset,89);
    case POINT_FIRST:return pointAt(hwnd,pid,140+offset,43);
    default:return 0;
    }
}
static int applyRoute(HWND hwnd,DWORD pid,enum RouteInput a){
    switch(a){
    case DISMISS_INBOX:return sendMenuKey(hwnd,pid,BACK_KEY);
    case RIGHT_TO_CFN:return sendMenuKey(hwnd,pid,RIGHT_KEY);
    case D_TO_CFN:return sendMenuKey(hwnd,pid,D_KEY);
    case POINT_CFN:return pointAt(hwnd,pid,103,69);
    case POINT_REPLAYS:return pointAt(hwnd,pid,196,89);
    case POINT_FIRST:return pointAt(hwnd,pid,140,43);
    case NEXT_TAB:return sendMenuKey(hwnd,pid,E_KEY);
    case PREV_TAB:return sendMenuKey(hwnd,pid,Q_KEY);
    case OPEN_GRID:return sendMenuKey(hwnd,pid,TAB_KEY);
    case TITLE_F:case ENTER_CFN:case ENTER_REPLAYS:case OPEN_FIRST:
        return sendMenuKey(hwnd,pid,CONFIRM_KEY);
    default:return 0;
    }
}
static const wchar_t *const routeLabels[]={
    L"识别游戏菜单",L"等待主菜单",L"等待综合菜单",L"确认 CFN 高亮",L"进入 CFN",
    L"确认精彩回放高亮",L"查找我的回放",L"确认回放标签",L"确认第一条回放",L"等待回放详情",L"回放已就绪"
};
