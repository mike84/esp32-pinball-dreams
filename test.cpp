#undef NDEBUG
#define PIN_HOST
#include "game.cpp"
#include <cassert>
#include <initializer_list>
using namespace pin;
#include "audit.h"
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    static uint8_t buf[bytes];data=buf;
    FILE *f=fopen("Pinball Dreams.img","rb");assert(f&&fread(buf,1,bytes,f)==bytes);fclose(f);
    static uint8_t all[extraBytes];library=all;
    f=fopen("pd-tables2.dat","rb");assert(f&&fread(all,1,extraBytes,f)==extraBytes);fclose(f);
    bool ok=music();assert(ok);printf("music %d\n",ok);int16_t samples[256];int peak=0;cue=14;
    for(int i=0;i<300;i++){if(ok)mix(samples);else break;for(int v:samples)if(abs(v)>peak)peak=abs(v);}
    assert(peak);printf("audio peak %d\n",peak);
    static uint16_t pixels[320*240];screen=pixels;
    auto shot=[](const char *name){render();auto fp=fopen(name,"wb");fwrite(screen,2,76800,fp);fclose(fp);};
    page=GAME;
    for(table=0;table<4;table++){
        g=Game{};
        for(int step=0;step<=200;step++){
            if(step)g.tick(DOWN);
            assert(g.x==309&&g.y==Game::restY&&g.vy==0);
            render();
            assert(pixels[(Game::restY-272-2)*320+308]==white);
            int top=492+int(g.charge*10+.5f);
            for(int y=490;y<=510;y++)for(int x=300;x<317;x++){
                auto pixel=pixels[(y-272)*320+x];
                if(x>=303&&x<=313&&y==top)assert(pixel==white);
                if(x>=303&&x<=313&&y>=492&&y<top)assert(pixel==0);
            }
        }
        if(table==3)shot("pulled.raw");
        g.tick(0);assert(g.mode==PLAY);
        for(int j=0;j<Game::springTicks;j++){
            assert(g.y==Game::restY&&g.vy==0);
            g.tick(0);
        }
        assert(g.vy<0&&g.y<Game::restY&&g.charge==0);
        render();assert(pixels[(492-272)*320+308]==white);
    }
    // Pop bumpers still score and make contact sounds, but the underlying
    // table artwork must not be covered by a score disc at the contact.
    for(table=0;table<4;table++){
        g=Game{};g.mode=PLAY;g.cam=0;g.shooter=false;g.x=160;g.y=206;
        mechanical=0;
        if(table)g.strikeTarget(7);else g.contact(7);
        assert(g.hit&&g.score==(table==3?1000:500)&&mechanical==29);
        g.hitX=160;g.hitY=120;render();
        static uint16_t before[320*224];
        memcpy(before,screen+16*320,sizeof before);
        g.hit=0;render();
        assert(!memcmp(before,screen+16*320,sizeof before));
    }
    // An actual launch must get to the skill lane after the old timeout.
    table=0;
    int skills=0;
    for(int pull=1;pull<=200;pull++){
        Game b;
        for(int n=0;n<pull;n++)b.tick(DOWN);
        b.tick(0);
        for(int n=0;n<1300&&b.mode==PLAY;n++){
            if(b.shooter)assert(b.warpTarget()==-1);
            b.tick(0);
            if(b.claimedWarp==0){
                assert(b.mult>=2&&!b.lanes&&b.warpTarget()==-1);
                if(n>240)skills++;
                break;
            }
        }
        if(pull==1)assert(b.mode==READY&&b.y==Game::restY&&b.laneTicks==-1);
    }
    printf("WARP shots collected after one second: %d / 200 pull strengths\n",skills);
    assert(skills>0);
    table=0;g=Game{};shot("ready.raw");
    for(int i=0;i<210;i++)g.tick(DOWN);
    for(int t=0;t<1150;t++){
        g.tick(t>=766&&t<805?B:0);
        if(t==250)shot("top.raw");
        if(t==778)shot("flip.raw");
    }
    printf("after flip %.0f %.0f score %d\n",g.x,g.y,g.score);
    Game drop;drop.mode=PLAY;drop.shooter=false;drop.x=150;drop.y=260;
    int fall=0;
    while(drop.y<450&&fall<500){drop.tick(0);fall++;}
    Game launch;for(int j=0;j<210;j++)launch.tick(DOWN);
    int upper=0,lower=0;
    for(int t=1;t<3000;t++){
        launch.tick(0);
        if(!upper&&launch.y<90)upper=t;
        if(upper&&launch.y>=420){lower=t;break;}
    }
    printf("Timing ms: drop %.0f launch %.0f return %.0f\n",fall/0.24,upper/0.24,lower/0.24);
    assert(fall>=235&&fall<=255&&upper>140&&upper<180&&lower>460);
    for(int effect:{1,27,29,32,34,35,37,42,43,45,46}){
        sound=effect;mix(samples);assert(jingle.active);
        int n=0,peakFx=0;
        while(jingle.active&&n++<1600){
            int v=jingle.sample(true);
            if(abs(v)>peakFx)peakFx=abs(v);
            for(int k=0;k<255;k++)jingle.sample(true);
        }
        assert(!jingle.active&&peakFx);
    }
    for(int id:{18,28,29,30}){
        mechanical=id;mix(samples);assert(impact.playing);
        for(int i=0;i<130;i++)mix(samples);
        assert(!impact.playing);
    }
    puts("11 cue patterns and 4 sample effects passed");
    Game lampsTest;uint16_t palette[256];bool lit[125]={},dim[125]={};
    for(int t=0;t<180;t++){
        lampsTest.tick(0);lampsTest.lamps(palette);
        for(int j=64;j<=124;j++){
            lit[j]|=palette[j]==colours[j+61];dim[j]|=palette[j]==colours[j];
        }
    }
    for(int j=64;j<=124;j++)assert(lit[j]&&dim[j]&&colours[j]!=colours[j+61]);
    cue=4;
    for(int t=0;t<4000;t++){mix(samples);assert(theme.order>=4&&theme.order<=8);}
    auto shotAt=[](float x,float y,float vx,float vy){
        Game b;b.mode=PLAY;b.shooter=false;b.x=x;b.y=y;b.vx=vx;b.vy=vy;b.age=400;
        for(int n=0;n<15;n++)b.tick(0);
        return b;
    };
    for(int i=0;i<4;i++){
        for(int dir:{-1,1})for(int speed:{120,360,630})for(int side:{-3,0,3}){
            Game lane;lane.mode=PLAY;lane.shooter=false;lane.age=400;
            lane.x=135+i*32+side;lane.y=(i==0||i==3?56:65)-dir*12;
            lane.vy=dir*speed;
            for(int n=0;n<65&&!lane.lanes;n++)lane.tick(0);
            if(lane.lanes!=(1<<i)||lane.score!=1000)printf("lane %d dir %d speed %d side %d result %d %d %.1f %.1f\n",i,dir,speed,side,lane.lanes,lane.score,lane.x,lane.y);
            assert(lane.lanes==(1<<i)&&lane.score==1000);
        }
        assert(shotAt(18,240+i*22,-180,0).fuel==(1<<i));
    }
    for(int i=0;i<5;i++)assert(shotAt(255+i*5,94+i*20,180,0).light==(1<<i));
    for(int i=0;i<3;i++)assert(shotAt(131+18*i,223+9*i,100,-180).red==(1<<i));
    assert(shotAt(31,114,0,-180).ramp==1);
    assert(shotAt(277,253,0,-180).sun==1);
    assert(shotAt(44,174,0,-180).trapTime>0);
    assert(shotAt(85,101,-165,-165).pair==1);
    assert(shotAt(64,122,-165,-165).pair==2);
    assert(shotAt(123,99,0,180).last==7);
    assert(shotAt(182,148,0,180).last==8);
    assert(shotAt(37,390,0,170).inlane==115);
    assert(shotAt(257,390,0,170).inlane==116);
    Game near;near.mode=PLAY;near.shooter=false;near.age=400;near.x=135;
    for(float y:{44.f,53.f,56.f,52.f,43.f}){near.y=y;near.switches(y);}
    assert(!near.lanes&&!near.score);
    near.tick(A);mechanical=29;mix(samples);assert(flipper.playing==banks[0]+25);
    Game prizes;
    prizes.light=31;prizes.capture();assert(prizes.extra==1);
    prizes.light=31;prizes.passage();assert(prizes.score>=5000000);
    prizes.letters=8;prizes.capture();assert(prizes.score>=10000000);
    for(int i=0;i<3;i++)prizes.sunRun();
    assert(prizes.hold);
    puts("Lamp banks, target switches, bonuses and 46 seconds of waiting music passed");
    int good=0;
    for(int side=0;side<2;side++){
        good=0;for(int delay=0;delay<210;delay++){
            Game b;b.mode=PLAY;b.shooter=false;b.x=side?257:37;b.y=390;b.vy=170;
            int arrival=0;
            for(int t=0;t<480;t++){

                if(!arrival&&b.y>436)arrival=t;
                b.tick(arrival&&t>=arrival+delay&&t<arrival+delay+40?(side?B:A):0);
                if(b.mode!=PLAY)break;
                if(arrival&&b.y<240){good++;break;}
            }
        }
        printf("return test %d good %d\n",side,good);assert(good>=30);
    }
    for(int side=0;side<2;side++){
        Game b;b.mode=PLAY;b.shooter=false;b.x=side?171:126;b.y=451;b.vy=190;
        for(int t=0;t<18;t++)b.tick(side?B:A);
        assert(b.vy< -300);
    }
    int points=0;
    for(int i=0;i<300;i++){
        Game b;
        for(int n=0;n<80+i%121;n++)b.tick(DOWN);
        for(int t=0;t<2400;t++){
            b.tick(((t+i)%98<25?A:0)|((t+3*i)%141<31?B:0)|(t%378==12?LEFT:0));
            assert(b.x>=0&&b.x<=320&&b.y>=0&&b.y<516&&b.cam>=0&&b.cam<=288);
            if(b.mode!=PLAY)break;
            points++;
            assert(!solid(int(b.x+.5f),int(b.y+.5f)));
            if(!b.trapTime){
                Surface test;
                assert(!surface(b.x,b.y,test)||test.depth<.25f);
            }
        }
    }
    printf("Clearance checked at %d positions, 72 WARP passes\n",points);
    Game b;b.tick(START);assert(paused);b.tick(0);b.tick(START);assert(!paused);
    for(int i=0;i<3;i++){
        b.mode=PLAY;b.shooter=false;b.y=506;b.vy=500;b.x=150;
        b.tick(0);assert(b.mode==DRAIN);
        for(int j=0;j<300;j++)b.tick(0);
    }
    assert(b.mode==OVER);b.tick(START);assert(b.mode==READY&&b.ball==1);
    for(int k:{0,3,14,26,30}){cue=k;for(int t=0;t<950;t++)mix(samples);}
    puts("300 trajectories, replay, both flippers, three balls, restart passed");
    for(int i=1;i<=10;i++){
        Game g;
        for(int j=0;j<i*20;j++)g.tick(DOWN);
        float top=512;int live=0;
        for(int t=0;t<4800;t++){
            g.tick(0);
            if(g.y<top)top=g.y;
            if(!g.shooter)live=1;
            if(i==10&&t%60==0&&t<1600)printf("%.0f %.0f ",g.x,g.y);
            if(g.mode!=PLAY)break;
        }
        printf("pull %d top %.0f live %d mode %d age %d score %d pos %.0f %.0f\n",i,top,live,g.mode,g.age,g.score,g.x,g.y);
    }
    for(int t=1;t<=4;t++){
        musicTable=t;
        if(t<4){
            const int waiting[]={4,2,5,10},playing[]={14,13,1,1};
            cue=4;mix(samples);assert(theme.order==waiting[t]);
            cue=14;mix(samples);assert(theme.order==playing[t]);
        }
        cue=14;int peak=0;
        for(int j=0;j<6500;j++){mix(samples);for(int v:samples)if(abs(v)>peak)peak=abs(v);}
        printf("Table audio %d peak %d\n",t,peak);assert(peak);
        if(t==4)break;
        table=t;
        for(int k=1;k<=(t==2?3:2);k++){
            Game b;b.mode=PLAY;b.shooter=false;
            const int coords[3][6]={{42,182,159,194},{57,204,91,204,224,204},{64,110,279,215}};
            b.x=coords[t-1][2*k-2];b.y=coords[t-1][2*k-1];b.vy=-530;
            for(int i=0;i<6;i++)b.tick(0);
            assert(b.ride==(k==3?1:k));
            for(int i=0;b.ride&&i<2400;i++)b.tick(0);
            assert(!b.ride&&b.score>0&&b.y>=390&&b.y<395);
            printf("ramp %d %d exit %.1f %.1f ride%d\n",t,k,b.x,b.y,b.ride);
            assert(b.vy>0&&b.vy<32&&b.vx==0);
            int ticks=0;
            while(b.y<442&&ticks<240){b.tick(0);ticks++;}
            printf("return %d %d to y442 in %.0f ms\n",t,k,ticks/0.24);
            assert(ticks>=90&&ticks<240&&b.mode==PLAY);
        }
        // Exercise nudges and moving bats at varying phases, including
        // weak ramp entries that have to roll back to the lower level.
        for(int j=0;j<2000;j++){
            Game b;
            for(int i=0;i<80+j%121;i++)b.tick(DOWN);
            int onRamp=0;
            for(int i=0;i<6400;i++){
                int key=(i+j)%148<35?A:(i+3*j)%139<38?B:(i+j)%321==0?UP:0;
                b.tick(key);
                if(b.mode!=PLAY)break;
                onRamp=b.ride?onRamp+1:0;
                if(b.x<0||b.x>=320||b.y<0||onRamp>1900)
                    printf("table %d trial %d tick %d ramp %d steps %d at %.2f %.2f v %.2f %.2f\n",t,j,i,b.ride,onRamp,b.x,b.y,b.vx,b.vy);
                assert(b.x>=0&&b.x<320&&b.y>=0&&onRamp<=1900);
            }
        }
        printf("Table %d sensors",t);
        for(int i=0;i<sensorCount[t];i++){assert(sensorHits[t][i]);printf(" %d",sensorHits[t][i]);}
        assert(bankHits[t][3]==(t==2?1:7));
        if(t==2)assert(bankHits[t][5]==7&&bankHits[t][11]);
        else assert(bankHits[t][9]==31);
        if(t==3)assert(bankHits[t][10]==7);
        printf(" banks");
        for(int b:bankHits[t])printf(" %d",b);
        puts("");
        int pinned=0,valid=0;
        for(int pull=80;pull<=200;pull++){
            Game b;for(int j=0;j<pull;j++)b.tick(DOWN);
            int idle=0;
            for(int j=0;j<5000;j++){
                b.tick(0);
                if(b.mode!=PLAY)break;
                assert(b.x>=0&&b.x<320&&b.y>=0);
                if(fabsf(b.vx)+fabsf(b.vy)<12&&!b.ride)idle++;else idle=0;
                if(idle>425){if(pinned<4)printf("pin %.0f %.0f\n",b.x,b.y);pinned++;break;}
                if(j==600&&!b.shooter)valid++;
            }
        }
        printf("Table %d: %d launches in play, %d stationary\n",t,valid,pinned);
        assert(valid>85&&pinned==0);
        for(int n=100;n<=200;n+=20){
            g=Game{};for(int i=0;i<n;i++)g.tick(DOWN);
            bool live=false;
            for(int i=0;i<3600;i++){
                g.tick(0);
                if(!g.shooter)live=true;
                if(n==200&&(i==250||i==2)){
                    char name[]="upper0.raw";name[5]+=t;
                    if(i==2)memcpy(name,"lower",5);
                    shot(name);
                }
                if(g.mode!=PLAY)break;
            }
            assert(live&&g.score>0);
            printf("%d:%d live%d score%d pos %.0f,%.0f mode%d\n",t,n,live,g.score,g.x,g.y,g.mode);
        }
    }
    audit();
    for(auto path:scorePaths)remove(path);
    loadScores();choose();table=0;
    auto press=[](int key){update(0);update(key);update(0);};
    shot("selection.raw");
    for(int i=0;i<4;i++){
        assert(table==i);press(A);assert(page==GAME);
        g.score=111111*(i+1);g.mode=DRAIN;g.ball=3;g.age=299;update(0);
        assert(page==INITIALS);press(UP);press(A);press(DOWN);press(A);press(UP);
        shot("initials.raw");press(A);assert(page==SCORES);
        loadScores();assert(book.rows[i][0].score==111111*(i+1));
        press(B);press(DOWN);
    }
    assert(table==0);
    for(int n=1;n<=6;n++)assert(saveScore(n*1000000,"ABC"));
    loadScores();assert(book.rows[0][4].score==2000000);
    assert(!saveScore(500,"ABC"));press(B);shot("scores.raw");
    FILE *broken=fopen(scorePaths[book.generation&1],"wb");fclose(broken);
    loadScores();assert(book.rows[0][0].score==5000000);
    puts("Initials, ranking and interrupted save recovery passed");
}
