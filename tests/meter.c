#include "../src/meter.h"
#include <assert.h>
#include <locale.h>
int main(void){
    setlocale(LC_CTYPE,"en_US.UTF-8");
    AudioMeter m={0};
    pushLevel(&m,32768);
    assert(m.bars[59]==12);
    for(int i=0;i<49;i++)pushLevel(&m,0);
    assert(m.quietTicks<QUIET_TICKS && m.bars[10]==12);
    pushLevel(&m,15);
    assert(m.quietTicks==QUIET_TICKS && !m.bars[59]);
    pushLevel(&m,16);
    assert(!m.quietTicks && m.bars[59]==1);
    memset(&m,0,sizeof m);
    assert(!m.quietTicks && !m.bars[59] && !m.bars[10]);
    wchar_t buf[32];
    sizeLabel(buf,0,0);assert(!wcscmp(buf,L"— MB"));
    sizeLabel(buf,123400000,0);assert(!wcscmp(buf,L"视频 123.4 MB"));
    sizeLabel(buf,5000000000ULL,1);assert(!wcscmp(buf,L"MP4 5000.0 MB"));
}
