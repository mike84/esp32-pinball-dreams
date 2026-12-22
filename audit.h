// Play-state audit. Sample the palette with attract and award flashes off.
// Exercise feature chains separately from the free-running physics tests.
static void audit(){
    int total=0;
    for(table=0;table<4;table++){
        Game b;
        bool lit[126]={},dim[126]={};
        auto reset=[&](){b=Game{};b.mode=PLAY;b.shooter=false;};
        auto observe=[&](){
            uint16_t pal[256];b.celebrate=0;
            assert(b.mode==PLAY);
            if(table)b.tableLights(pal);else b.lamps(pal);
            const auto c=table?(const uint16_t*)(library+palettes[table]):colours;
            for(int i=64;i<64+lights[table];i++){
                assert(c[i]!=c[i+lights[table]]);
                lit[i]|=pal[i]==c[i+lights[table]];
                dim[i]|=pal[i]==c[i];
            }
        };
        auto sw=[&](int id){
            const auto s=sensors[table][id];
            b.ride=s.upper;b.visited=0;b.switchWait=0;b.trapTime=0;
            b.x=(s.left+s.right)/2;b.y=s.bottom;b.vy=-200;b.vx=-200;
            b.tableSwitches(b.x,b.y+1);
            assert(b.lastSwitch==id);
            if(b.mode==PLAY)observe();
        };
        auto target=[&](int kind,int x,int y){
            b.x=x;b.y=y;b.cool=0;
            if(table)b.strikeTarget(kind);else b.contact(kind);
            observe();
        };
        reset();observe();b.age=360;observe();
        if(table){
            for(int id=0;id<sensorCount[table];id++){
                reset();auto s=sensors[table][id];
                b.ride=!s.upper;b.x=s.left;b.y=s.bottom;b.vy=0;
                b.tableSwitches(b.x,b.y+1);assert(b.lastSwitch==-1);
                reset();b.tilt=1;b.sensor(id);assert(!b.score&&b.lastSwitch==-1);
                reset();sw(id);
                int score=b.score;b.sensor(id);assert(score==b.score);
            }
            reset();
            for(int j=0;j<7;j++){sw(0);sw(1);sw(2);assert(!b.lanes);}
            assert(b.mult==(table==1?7:10));
            b.save=50;observe();
        }
        if(!table){
            for(int tick:{0,49,50,99,959}){
                reset();b.laneTicks=tick;
                uint16_t pal[256];b.lamps(pal);
                assert(pal[69]==colours[69+(tick%100<50?61:0)]);
                assert(b.warpTarget()==0);
                b.x=135;b.y=48;b.switches(47);b.y=64;b.switches(63);
                assert(b.mult==2&&b.lanes==0&&b.warpTarget()==-1);
                b.y=48;b.switches(49);assert(b.mult==2&&b.lanes==1);
                b.ready();assert(b.warpTarget()==-1);
            }
            reset();b.laneTicks=960;assert(b.warpTarget()==1);
            b.laneTicks=1200;assert(b.warpTarget()==-1);
            reset();
            for(int i=0;i<6;i++){b.multiplier();observe();}
            assert(b.mult==8&&b.score==1000000);
            reset();
            for(int j=0;j<3;j++){
                for(int i=0;i<5;i++)target(9,265,94+i*20);
                assert(b.light==31);
                if(!j)b.capture();else b.passage();
                assert(!b.light);observe();
            }
            assert(b.extra==1&&b.score>=15000000);
            for(int i=0;i<8;i++){
                for(int j=0;j<3;j++)target(3,131+18*j,223+9*j);
                assert(b.letters==i+1);
            }
            b.capture();assert(!b.letters);observe();
            for(int i=0;i<4;i++)target(10,8,240+22*i);
            assert(b.fuel==15);
            for(int i=0;i<7;i++){b.passage();observe();}
            assert(b.planet==1&&b.ramp==6&&!b.fuel);
            b.rampTime=1;b.tick(0);assert(!b.ramp);
            for(int i=0;i<9;i++){b.sunRun();observe();}
            assert(b.hold&&b.scoreBonus&&b.doubleBonus);
            b.capture();observe();assert(!b.scoreBonus);
            target(5,85,101);target(5,64,122);assert(!b.pair);
            target(5,64,122);
            for(int i=0;i<2;i++){
                target(2,i?220:70,400);
                b.x=i?264:35;b.y=396;b.switches(395);observe();
            }
            reset();
            for(int i=0;i<4;i++){
                b.age=400;b.x=135+32*i;b.y=42;b.switches(41);b.y=76;b.switches(75);observe();
            }
            assert(b.mult==2);
            b.x=231;b.y=42;b.switches(41);b.y=76;b.switches(75);observe();
            for(int i=0;i<3;i++)b.sunRun();
            b.x=145;b.y=509;b.tick(0);b.age=299;b.tick(0);
            b.tick(DOWN);b.tick(0);observe();
        }
        if(table==1){
            for(int tick:{0,48,719}){
                reset();b.lanes=1;b.laneTicks=tick;
                uint16_t pal[256];b.tableLights(pal);
                const auto c=(const uint16_t*)(library+palettes[1]);
                assert(pal[77]==c[77+(tick%96<48?46:0)]);
                sw(0);assert(b.score==1005000);
            }
            b.laneTicks=720;assert(b.arrow()==1);
            reset();
            for(int i=0;i<5;i++){
                int oldTicket=b.progress;
                for(int j=0;j<5;j++)target(9,30,210+j*18);
                assert(b.progress==(oldTicket+1)%5);
                for(int j=0;j<3;j++)target(3,225,231+j*17);
                assert(b.feature==i+1);sw(6);assert(!b.feature);
            }
            assert(b.extra==1);
            reset();b.x=160;b.y=189;b.vy=-100;b.tableSwitches(160,191);
            assert(b.ride&&!b.score);b.y=191;b.vy=80;b.tableSwitches(160,189);
            assert(!b.ride&&!b.score&&!b.miles);
            reset();sw(8);int before=b.score;sw(8);
            assert(b.score-before==1100000&&b.miles==2);
            for(int i=0;i<10;i++)sw(9);
            assert(b.miles==12);sw(7);assert(!b.miles);
            for(int i=0;i<6;i++){b.age=i;sw(7);sw(5);assert(b.spin==i+1&&!b.sun);}
            reset();
            for(int i=0;i<6;i++){b.laneTicks=i*720;sw(i%3);}
            assert(b.score>=41000000);
        }
        if(table==2){
            reset();
            for(int i=0;i<3;i++)for(int j=0;j<3;j++)target(5,41,303+j*16);
            assert(b.tour==3);sw(14);assert(!b.tour&&(b.spin&16));
            for(int i=0;i<6;i++){
                target(3,125,208);target(11,249,298);sw(7);
            }
            assert(!b.chart&&!b.usa&&b.score>=12000000);
            reset();
            for(int i=0;i<6;i++)sw(9);
            assert(b.stage==2);
            for(int i=0;i<9;i++)sw(6);
            assert(b.stage==3);
            for(int i=0;i<9;i++)sw(8);
            assert(b.stage==4&&b.extra==1&&b.hold);sw(12);sw(5);assert(!b.spin&&b.extra==2&&b.hold);
        }
        if(table==3){
            reset();b.spin=1;b.age=4;sw(7);
            assert(b.returnsLit&&!b.extra&&!b.hurry);
            sw(3);assert(!b.returnsLit&&b.extra==1&&b.hurry==8*240);
            sw(4);assert(b.extra==1);
            reset();b.rightPrize=4;sw(8);
            assert(b.loopTime==5*240&&b.hurry==8*240&&b.score==0);
            b.tick(0);int value=b.hurry*800;
            sw(8);assert(!b.hurry&&b.score==value);
            reset();b.ride=2;b.entryY=211;b.entryLeft=268;b.entryRight=290;
            b.x=269.073f;b.y=210.955f;b.vx=29.4f;b.vy=26.4f;
            for(int i=0;i<10;i++)b.tick(0);
            assert(!b.ride&&b.y>211);
            reset();sw(12);sw(13);assert(b.score==1050000);
            b.rampTime=1;b.ride=0;b.tick(0);int before=b.score;sw(12);assert(b.score-before==50000);
            sw(13);
            for(int i=0;i<3;i++){sw(12);sw(13);}
            assert(b.midnight==30*240);sw(12);assert(b.score>=10000000);
            b.hurry=1;b.midnight=1;b.tick(0);assert(!b.midnight&&!b.hurry);
            reset();
            for(int i=0;i<5;i++){
                for(int j=0;j<3;j++)target(3,157+18*j,190);
                assert(b.feature==i+1);sw(8);sw(9);
            }
            sw(5);assert(!b.feature);
            for(int i=0;i<3;i++)for(int j=0;j<5;j++)target(9,65,134+j*18);
            assert(b.middle==3);
            for(int i=0;i<9;i++)for(int j=0;j<3;j++)target(10,258,293+16*j);
            assert(b.grave==9&&b.spin);sw(7);assert(!b.spin);
            sw(6);assert(!b.grave);
            b.age=10;sw(6);sw(6);sw(6);assert(b.init==3);
            sw(5);assert(b.locked&&b.multi&&b.mode==READY);
            b.mode=PLAY;b.shooter=false;before=b.score;int pot=b.jackpot;
            sw(6);assert(!b.multi&&b.score-before==pot*2);
            b.trapTime=0;b.x=145;b.y=509;b.tick(0);assert(b.mode==DRAIN);
            b.age=299;b.tick(0);assert(b.ball==1&&!b.locked&&b.mode==READY);
        }
        reset();b.hold=true;b.mult=2;b.bonus=5000;b.x=145;b.y=509;b.tick(0);
        assert(b.score==10000&&b.bonus==5000&&b.mult==2&&!b.hold);
        reset();b.tilt=1;b.bonus=5000;b.x=145;b.y=509;b.tick(0);assert(!b.score&&!b.bonus);
        for(int i=64;i<64+lights[table];i++){
            if(!lit[i]||!dim[i])printf("Uncovered table %d lamp %d lit %d dim %d\n",table,i,lit[i],dim[i]);
            else total++;
        }
    }
    table=0;printf("Play-state lamps %d / 220\n",total);
    assert(total==220);
}
