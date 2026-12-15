#include "../src/history.h"
#include <assert.h>

static Frame detail,second,list,next,blank;
static void readSample(Frame f,int index){
    assert(!fseek(stdin,index*PIX,SEEK_SET));
    assert(fread(f,1,PIX,stdin)==PIX);
}
static int hold(Navigation *n,const Frame f){
    for(int i=0;i<2;i++)assert(advanceMenu(n,f)==IDLE);
    return advanceMenu(n,f);
}
int main(int argc,char **argv){
    assert(argc==3);
    static Session s;
    char file[52]={0};
    readSample(detail,325);
    if(!strcmp(argv[1],"store")){
        assert(decide(&s,1,detail,0,file)==RECORD_NEW);
        assert(!rememberMovie("SF6_Spark_20261214_231211_042_manual.mp4",&s.seen[0]));
        assert(!rememberMovie("SF6_Spark_20261214_231211_042.part.mp4",&s.seen[0]));
        assert(rememberMovie(argv[2],&s.seen[0]));
    }else if(!strcmp(argv[1],"absent")){
        assert(decide(&s,1,detail,0,file)==RECORD_NEW);
        assert(!s.visited && !s.skipped);
    }else if(!strcmp(argv[1],"lookup")){
        for(int i=322;i<=325;i++){
            readSample(detail,i);
            assert(findMovie(detail,file)==1 && !strcmp(argv[2],file));
        }
        static Session repeat;
        repeat.allowRerecord=1;
        assert(decide(&repeat,2,detail,0,file)==RECORD_NEW);
        repeat.visited++;
        assert(decide(&repeat,2,detail,0,file)==LOOPED);
        assert(decide(&s,1,detail,0,file)==ALL_DONE && s.visited==1 && s.skipped==1);
    }else if(!strcmp(argv[1],"two")){
        memcpy(second,detail,PIX);
        for(int y=24;y<=26;y++)for(int x=67;x<86;x++)second[y*320+x]=x%2?215:25;
        assert(decide(&s,2,detail,0,file)==VERIFY_BACK);
        assert(decide(&s,2,detail,1,file)==GO_BACK);
        assert(decide(&s,2,second,0,file)==ALL_DONE);
        assert(s.visited==2 && s.skipped==2);
    }else if(!strcmp(argv[1],"navigate")){
        Navigation nav={.stage=CHECK_DETAIL};
        assert(hold(&nav,detail)==NEXT_READY);
        assert(decide(&s,2,detail,0,file)==VERIFY_BACK);
        assert(decide(&s,2,blank,1,file)==BAD_IMAGE);
        assert(decide(&s,2,detail,1,file)==GO_BACK);
        nav.stage=CHECK_LIST;
        readSample(list,1020);memcpy(next,list,PIX);
        assert(hold(&nav,list)==MOVE_DOWN);
        for(int y=35;y<53;y++){
            memcpy(next+y*320,list+(y+20)*320,320);
            memcpy(next+(y+20)*320,list+y*320,320);
        }
        assert(hold(&nav,next)==PRESS_F);
        assert(decide(&s,2,detail,0,file)==LOOPED);
        memcpy(second,detail,PIX);
        for(int y=24;y<=26;y++)for(int x=67;x<86;x++)second[y*320+x]=x%2?215:25;
        assert(hold(&nav,second)==NEXT_READY);
        assert(decide(&s,2,second,0,file)==RECORD_NEW);
        assert(s.visited==1 && s.skipped==1);
        assert(rememberMovie("SF6_Spark_20261214_231212_043.mp4",&s.seen[1]));
        assert(decide(&s,2,blank,0,file)==BAD_IMAGE);
        for(int y=20;y<=22;y++)for(int x=215;x<241;x++)detail[y*320+x]=x%2?210:20;
        assert(decide(&s,2,detail,0,file)==RECORD_NEW);
    }else assert(0);
    puts(argv[1]);
}
