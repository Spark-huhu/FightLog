#pragma once
#include <shellapi.h>

// Use a private hidden window for the tray, even under Windows Terminal.
enum Lamp { LAMP_IDLE, LAMP_CAPTURING, LAMP_DONE, LAMP_WARNING };
static NOTIFYICONDATAW tray;
static HICON lamps[4];
static int installed;

static HICON tintLamp(DWORD rgb){
    BITMAPINFO bi={0};
    bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=32;
    bi.bmiHeader.biHeight=-32;
    bi.bmiHeader.biPlanes=1;
    bi.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HDC dc=CreateCompatibleDC(NULL);
    if(!dc)return NULL;
    HBITMAP color=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    HICON result=NULL;
    if(color){
        HGDIOBJ old=SelectObject(dc,color);
        ZeroMemory(pixels,32*32*4);
        BOOL drawn=DrawIconEx(dc,0,0,lamps[LAMP_CAPTURING],32,32,0,NULL,DI_NORMAL);
        GdiFlush();
        SelectObject(dc,old);
        // Repaint only the top-left sprocket. Keep other orange pixels intact.
        for(int y=4;y<=9;y++)for(int x=1;x<=4;x++){
            int dx=2*x-5,dy=2*y-13;
            pixels[y*32+x]=0xff000000u | ((dx*dx+dy*dy<=18)?rgb:0x101010);
        }
        DWORD bits[32]={0};
        ICONINFO info={0};
        info.fIcon=TRUE;
        info.hbmMask=CreateBitmap(32,32,1,1,bits);
        info.hbmColor=color;
        if(drawn && info.hbmMask)result=CreateIconIndirect(&info);
        if(info.hbmMask)DeleteObject(info.hbmMask);
        DeleteObject(color);
    }
    DeleteDC(dc);
    return result;
}
static void showLamp(enum Lamp lamp,const wchar_t *text){
    wchar_t title[128];
    swprintf(title,128,L"%ls  |  拳迹 FightLog Lite v" SF6_WIDE(SF6_VERSION) L" · 12 Mbps",text);
    SetConsoleTitleW(title);
    if(!tray.hWnd || !lamps[lamp])return;
    if(tray.hIcon!=lamps[lamp]){
        tray.hIcon=lamps[lamp];
        HWND console=GetConsoleWindow();
        if(console && IsWindowVisible(console)){
            for(int i=0;i<2;i++)
                SendMessageTimeoutW(console,WM_SETICON,i,(LPARAM)tray.hIcon,SMTO_ABORTIFHUNG,50,NULL);
        }
    }
    wcscpy(tray.szTip,title);
    tray.uFlags=NIF_ICON|NIF_TIP;
    if(!installed || !Shell_NotifyIconW(NIM_MODIFY,&tray))
        installed=Shell_NotifyIconW(NIM_ADD,&tray);
}
static void initLamp(void){
    tray.cbSize=sizeof tray;
    tray.uID=1;
    tray.hWnd=CreateWindowW(L"STATIC",L"FightLog",0,0,0,0,0,HWND_MESSAGE,NULL,GetModuleHandleW(NULL),NULL);
    lamps[LAMP_CAPTURING]=(HICON)LoadImageW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(1),IMAGE_ICON,32,32,0);
    if(lamps[LAMP_CAPTURING]){
        lamps[LAMP_IDLE]=tintLamp(0xfff7e8);
        lamps[LAMP_DONE]=tintLamp(0x39df89);
        lamps[LAMP_WARNING]=tintLamp(0xffcc33);
    }
    showLamp(LAMP_IDLE,L"等待录制");
}
static void closeLamp(void){
    if(installed)Shell_NotifyIconW(NIM_DELETE,&tray);
    if(tray.hWnd)DestroyWindow(tray.hWnd);
    for(int i=0;i<4;i++)if(lamps[i])DestroyIcon(lamps[i]);
}
