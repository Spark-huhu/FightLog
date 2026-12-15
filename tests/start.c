#include "../src/start.h"
#include <assert.h>
int main(void){
    assert(startAction(0,10000,0,0)==WAIT_START);
    assert(startAction(0,10000,1,0)==BEGIN_CAPTURE);
    assert(startAction(5000,4999,0,0)==WAIT_START);
    assert(startAction(5000,5000,0,0)==BEGIN_CAPTURE);
    assert(startAction(5000,5000,1,1)==CANCEL_START);
    assert(startAction(5000,4999,0,1)==CANCEL_START);
    assert(startAction(5000,9000,0,0)==CANCEL_START);
}
