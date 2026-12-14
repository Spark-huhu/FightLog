#include <assert.h>
#include <stdio.h>
#include "../src/match.h"
static Frame menu,other,blank;
int main(void){
    for(int i=0;i<PIX;i++){menu[i]=rand()%210;other[i]=rand()%210;}
    assert(score(blank,blank)==-1);
    assert(score(menu,menu)==100);
    assert(score(menu,other)<40);
    for(int i=0;i<PIX;i++)other[i]=menu[i]+10;
    assert(score(menu,other)==100);
    Watch w={0};
    for(int i=0;i<150;i++)assert(!finished(&w,100,i));
    for(int i=150;i<170;i++)assert(!finished(&w,12,i));
    for(int i=170;i<177;i++)assert(!finished(&w,91,i));
    assert(!finished(&w,20,177));
    for(int i=178;i<185;i++)assert(!finished(&w,90,i));
    assert(finished(&w,90,185));
    puts("watch: OK");
}
