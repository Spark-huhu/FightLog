#include <locale.h>
#include "../src/timer.h"
#include <assert.h>
int main(void){
    setlocale(LC_CTYPE,"en_US.UTF-8");
    wchar_t label[64];
    recLabel(label,1,1,10);
    assert(!wcscmp(label,L"REC 00:00:00  ·  第 1 / 10 条"));
    recLabel(label,120,1,10);
    assert(!wcsncmp(label,L"REC 00:00:59",12));
    recLabel(label,121,1,10);
    assert(!wcsncmp(label,L"REC 00:01:00",12));
    recLabel(label,1,7,10);
    assert(!wcscmp(label,L"REC 00:00:00  ·  第 7 / 10 条"));
}
