#pragma once
#include "route.h"

// Shared by the Windows input adapter and the offline keyboard simulation.
enum MenuKey { NO_KEY, CONFIRM_KEY, DOWN_KEY, BACK_KEY, TAB_KEY, Q_KEY, E_KEY,
               D_KEY, A_KEY, S_KEY, W_KEY };
typedef struct { const char *name; unsigned short scan; int extended; } KeySpec;
static const KeySpec menuKeys[]={
    [CONFIRM_KEY]={"F",0x21,0}, [DOWN_KEY]={"Down",0x50,1},
    [BACK_KEY]={"Esc",0x01,0}, [TAB_KEY]={"Tab",0x0f,0},
    [Q_KEY]={"Q",0x10,0}, [E_KEY]={"E",0x12,0},
    [D_KEY]={"D",0x20,0}, [A_KEY]={"A",0x1e,0},
    [S_KEY]={"S",0x1f,0}, [W_KEY]={"W",0x11,0}
};
static inline enum MenuKey routeKey(enum RouteInput a){
    switch(a){
    case DISMISS_INBOX:return BACK_KEY;
    case D_TO_CFN:case CARD_RIGHT:return D_KEY;
    case CARD_LEFT:return A_KEY;
    case ROW_UP:return W_KEY;
    case NEXT_TAB:return E_KEY;
    case PREV_TAB:return Q_KEY;
    case OPEN_GRID:return TAB_KEY;
    case TITLE_F:case ENTER_CFN:case ENTER_REPLAYS:case OPEN_FIRST:return CONFIRM_KEY;
    default:return NO_KEY;
    }
}
static inline enum MenuKey navKey(enum NavAction a){
    switch(a){
    case MOVE_DOWN:return S_KEY;
    case FALLBACK_DOWN:return DOWN_KEY;
    case PRESS_F:return CONFIRM_KEY;
    default:return NO_KEY;
    }
}
