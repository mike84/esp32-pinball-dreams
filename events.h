    // Target banks, feature progress and awards for the raised tables.
    int progress=0,stage=0,feature=0,targets=0,sideBank=0,run=0;
    int ride=0,midnight=0,tour=0,chart=0,usa=0;
    int complete[3]={};
    int green=0,topStep=0,tourStep=0,middleStep=0,jackpot=1000000,prize=0,rightPrize=0,arrows=0,spin=0;
    int init=0,grave=0,rip=0,middle=0,loopTime=0,miles=0,hurry=0;
    int visited=0,switchWait=0,lastSwitch=-1;
    bool locked=false,multi=false,returnsLit=false;
    float hitX=0,hitY=0;
    void grow(){if(jackpot<9900000)jackpot+=10000*(1+age%10);}
    void collect(int factor=1){
        award(jackpot*factor,factor==2?"MULTI JACKPOT":factor==3?"SUPER JACKPOT":"JACKPOT",32);
        jackpot=1000000;
    }
    void bonusPrize(int type){
        if(type==0){hold=true;award(0,"HOLD BONUS",34);}
        if(type==1)award(bonus*mult,"SCORE BONUS",42);
        if(type==2){bonus=int(clamp(bonus*2,0,10000000));award(0,"DOUBLE BONUS",34);}
        if(type==3){extra++;award(0,"EXTRA BALL",29);}
    }
    void advanceBonus(){
        if(mult>=(table==1?7:10)){
            if(table==2)bonusPrize(2);else award(1000000,"MILLION",35);
            return;
        }
        mult+=table==3?(mult==1?1:2):table==2&&mult>=4?2:1;
        award(10000,"MULTIPLIER",27);
        if(table==3&&mult>=6){doubleBonus=true;if(mult==10)bonusPrize(3);}
    }
    int arrow()const{return mode==PLAY&&!shooter&&!tilt&&laneTicks>=0?laneTicks/720%3:-1;}
    void rollover(int id){
        lanes|=1<<id;
        award(5000,table==1?"ARROW":table==2?"STAR":"DIE",46);
        if(table==1&&id==arrow()){
            static constexpr int value[]={1,2,3,5,10,20};
            award(value[arrows]*1000000,"ARROW BONUS",35);arrows=(arrows+1)%6;
        }
        if(lanes==7){lanes=0;advanceBonus();}
    }
    void strikeTarget(int kind){
        int face=0;
        if(table==1)face=kind==9?int(clamp((y-202)/18,0,4)):int(clamp((y-224)/17,0,2));
        if(table==2&&kind==5)face=int(clamp((y-294)/16,0,2));
        if(table==3)face=kind==9?int(clamp((y-124)/18,0,4)):
            kind==3?int(clamp((x-148)/18,0,2)):int(clamp((y-285)/16,0,2));
        if(tilt||kind<=0||(cool&&kind==last&&face==lastFace&&fabsf(x-hitX)+fabsf(y-hitY)<14))return;
        hitX=x;hitY=y;last=kind;lastFace=face;cool=28;hit=24;
        if(kind==2||kind==7){
            mechanical=29;award(kind==7?(table==3?1000:500):100,kind==7?"BUMPER":"SLING",0);return;
        }
        if(bonus<9900000)bonus+=1000;
        int bit=1<<face;
#ifdef PIN_HOST
        bankHits[table][kind]|=bit;
#endif
        award(10000,"TARGET",43);
        if(table==1){
            if(kind==9){
                targets|=bit;
                if(targets==31){complete[0]=96;targets=0;progress=(progress+1)%5;award(25000,"TICKET UP",1);}
            }else if(kind==3){
                sideBank|=bit;
                if(sideBank==7){
                    complete[1]=96;sideBank=0;green=green%5+1;feature=green;
                    if(rightPrize==3)collect();else bonusPrize(rightPrize);
                    rightPrize=(rightPrize+1)%4;
                }
            }
        }else if(table==2){
            if(kind==5){
                targets|=bit;
                if(targets==7){bankFlash=96;targets=0;tourStep=tourStep%3+1;tour=tourStep;award(50000,"TOUR LIT",1);}
            }else if(kind==3||kind==11){
                feature|=kind==3?1:2;message=kind==3?"EURO CHART":"USA CHART";
            }
        }else if(kind==3){
            sideBank|=bit;
            if(sideBank==7){complete[1]=96;sideBank=0;green=green%5+1;feature=green;award(150000,"TOP TRAP LIT",42);}
        }else if(kind==9){
            targets|=bit;
            if(targets==31){complete[0]=96;targets=0;middleStep=middleStep%3+1;middle=middleStep;award(100000,"MIDDLE LIT",29);}
        }else if(kind==10){
            rip|=bit;
            if(rip==7){complete[2]=96;rip=0;spin=1;if(grave<9)grave++;award(25000,grave==9?"JACKPOT LIT":"GRAVEYARD",37);}
        }
    }
    void steelTrap(bool top){
        if(!top){
            if(!feature){grow();award(0,"JACKPOT UP",37);return;}
            if(feature==1)stage=(stage+1)%5;
            if(feature==3)progress=(progress+1)%5;
            if(feature==5)bonusPrize(3);
            else award(feature==2?1000000:feature==4?5000000:0,"GREEN BONUS",35);
            feature=0;return;
        }
        if(sun){
            sun=0;spin=age%6+1;
            if(spin==1)bonusPrize(3);
            else if(spin==3)collect();
            else if(spin==5){progress=(progress+1)%5;award(0,"TICKET UP",1);}
            else award(spin/2*1000000,"WHEEL",35);
        }else if(prize){bonusPrize(prize-1);prize=0;}
        else {grow();award(0,"JACKPOT UP",37);}
    }
    void tunnel(int n){
        int shift=n*3,bank=(sideBank>>shift)&7;
        sideBank|=(bank+1)<<shift;
        award(10000,"TUNNEL",37);
        if(((sideBank>>shift)&7)!=7)return;
        complete[n]=96;sideBank&=~(7<<shift);
        if(n==0){
            if(stage<3)stage=3;
            bonusPrize(prize==0?0:3-prize);
            prize=(prize+1)%3;
        }else if(n==1){
            if(stage<2)stage++;
            award(25000,"FORMAT UP",27);
        }else{
            if(rightPrize==2){stage=4;award(1000000,"MEGA HIT",35);}
            else bonusPrize(rightPrize+2);
            rightPrize=(rightPrize+1)%3;
        }
    }
    void leftPass(){
        if(!spin){grow();award(0,"JACKPOT UP",37);return;}
        if(spin&1)bonusPrize(0);
        if(spin&2)bonusPrize(2);
        if(spin&4)bonusPrize(1);
        if(spin&8)bonusPrize(3);
        if(spin&16)collect();
        if(spin&32)award(5000000,"MEGA HIT",35);
        spin=0;
    }
    void record(){
        static constexpr int format[]={100,250,500,750,1000};
        award(format[stage]*1000,"RECORD",1);
        if(feature)spin|=1<<(chart+usa)%3;
        if((feature&1)&&++chart==6){chart=0;spin|=32;award(5000000,"EURO NO 1",32);}
        if((feature&2)&&++usa==6){usa=0;spin|=32;award(5000000,"USA NO 1",32);}
        feature=0;
    }
    void nightmareTrap(int id){
        if(id==6){
            if(multi){collect(2);multi=false;return;}
            else if(grave==9){grave=0;collect();return;}
            else if(middle==3)collect(3);
            else if(middle)bonusPrize(middle==1?1:3);
            else award(25000,"INIT",37);
            middle=0;
            if(!locked&&init<3&&++init==3)award(0,"LOCK LIT",42);
            return;
        }
        if(init==3&&!locked){
            init=0;locked=multi=true;ready();saved=true;
            award(0,"MULTI JACKPOT",42);return;
        }
        if(id==5){
            if(doubleBonus){bonusPrize(2);doubleBonus=false;}
            if(feature==1){if(progress<5)progress++;award(0,"EXTRA HOUR",34);checkMidnight();}
            if(feature==2)award(50000*(1+age%20),"SCORE BONUS",42);
            if(feature==3)bonusPrize(0);
            if(feature==4)bonusPrize(3);
            if(feature==5)award(10000000,"TEN MILLION",35);
            feature=0;
        }else if(spin){
            spin=0;
            switch(age%8){
            case 0:award(100000,"SPIN",35);break;
            case 1:bonusPrize(0);break;
            case 2:award(3000000,"SPIN",35);break;
            case 3:award(10000000,"SPIN",35);break;
            case 4:returnsLit=true;award(0,"RETURNS LIT",34);break;
            case 5:bonusPrize(3);break;
            case 6:award(score,"CATCH UP",35);break;
            case 7:collect();break;
            }
        }else{grow();award(0,"JACKPOT UP",37);}
    }
    void checkMidnight(){
        if(stage==5&&progress==5){midnight=hurry=240*30;stage=progress=0;award(1000000,"MIDNIGHT",32);}
    }
    void rampScore(int which){
        if(bonus<9900000)bonus+=5000;
        if(table==1){
            static const int ticket[]={100,250,500,750,1000},carrier[]={100,200,500,1000,2000};
            if(which==1)award(ticket[progress]*1000,"TICKET",1);
            else award(carrier[stage]*1000,"CARRIER",1);
            if(rampTime&&run==which)award(1000000,"REPEAT",35);
            if(++miles%3==0){topStep=topStep%3+1;prize=topStep;}
        }else if(table==2){
            if(which==1){
                if(tour){award(500000<<(tour-1),"TOUR",35);if(tour==3)spin|=16;tour=0;}
                else award(50000,"LEFT RAMP",1);
            }else record();
        }else{
            grow();
            award(midnight?5000000:rampTime&&run!=which?1000000:50000,midnight?"MIDNIGHT":rampTime&&run!=which?"COMBO":"HOUR",35);
            if(which==1&&progress<5)progress++;
            if(which==2&&stage<5)stage++;
            checkMidnight();
        }
        rampTime=240*8;run=which;
    }
    // DOS contacts describe the ball centre, already inset by its radius.
    // Sample both crossed edges on diagonal steps to catch one-pixel seams.
    void rail(float ox,float oy){
        int ix=int(x+.5f),iy=int(y+.5f),px=int(ox+.5f),py=int(oy+.5f);
        auto check=[&](int u,int v){
            if(unsigned(u)>=320||unsigned(v)>=512)return false;
            auto cell=library+masks[table]+2*(u+320*(v+(ride?512:0)));
            int k=cell[1];
            if(!k||(k==15&&(shooter||(table==1&&u==175&&vx<0))))return false;
            float angle=cell[0]*.0245436926f;
            float nx=-sinf(angle),ny=cosf(angle);
            float dot=nx*vx+ny*vy;
            // Switching layers can put the centre in a one-pixel ramp lip.
            // Don't pin it there when it's already moving away from the rail.
            if(dot>=0&&(k==15||u!=ix||v!=iy||(ix==px&&iy==py)))return false;
            int kind=0;
            if(k==23)kind=7;
            if(k==35)kind=2;
            if(k==55)kind=u<100?9:3;
            if(k==51)kind=table==2?(u<80?5:u<160?3:11):(u<100?9:u<220?3:10);
            if(v>420)kind=-1;
            x=ox+nx*.48f;y=oy+ny*.48f;
            if((int(x+.5f)==u&&int(y+.5f)==v)){x=ox;y=oy;}
            if(dot>=0)return true;
            if(ride||shooter){
                // Low-loss curved guides. Preserve momentum around tight bends.
                float speed=sqrtf(vx*vx+vy*vy);
                vx-=1.12f*dot*nx;vy-=1.12f*dot*ny;
                float scale=clamp(speed/sqrtf(vx*vx+vy*vy),1,1.17f);
                vx*=scale;vy*=scale;
            }else rebound(nx,ny,kind,0);
            return true;
        };
        if(check(ix,iy))return;
        if(ix!=px&&iy!=py&&!check(px,iy))check(ix,py);
    }
    int entryLeft=0,entryRight=0,entryY=0;
    void sensor(int id){
        if(tilt||(switchWait&&lastSwitch==id))return;
        if(ride){
            if(visited&(1<<id))return;
            visited|=1<<id;
        }
#ifdef PIN_HOST
        sensorHits[table][id]++;
#endif
        lastSwitch=id;switchWait=36;
        if(id<=2){rollover(id);return;}
        if(id==3||id==4){
            inlane=id-2;if(bonus<9900000)bonus+=5000;
            award(5000,"RETURN",0);
            if(table==3&&returnsLit){
                returnsLit=false;
                if(hurry<240*8)hurry=240*8;
                bonusPrize(3);
            }
            return;
        }
        if(id==(table==1?14:10)||id==(table==1?15:11)){
            inlane=0;award(10000,"OUTLANE",0);return;
        }
        if((table==1&&(id==5||id==6))||(table==3&&id>=5&&id<=7)){
            if(vy>=0)return;
            vx=vy=0;trapTime=120;mechanical=30;
            if(table==1)steelTrap(id==5);else nightmareTrap(id);
            return;
        }
        if(table==1){
            if(id==7){
                sun=1;stage=(stage+1)%5;
                if(miles>=10){collect();miles=0;}
                else if(miles>=5){bonusPrize(3);miles=0;}
                else award(50000,"TUNNEL",37);
            }else if(id==8||id==9)rampScore(id-7);
            else if(id==10||id==11)award(5000,"RAIL BONUS",0);
            else if(id==12||id==13)mechanical=30;
        }else if(table==2){
            if(id==5&&vy<0)leftPass();
            if(id==6)tunnel(0);
            if(id==7)rampScore(2);
            if(id==8)tunnel(2);
            if(id==9&&vy<0)tunnel(1);
            if(id==12){spin|=8;award(25000,"XB LIT",1);}
            if(id==13)grow();
            if(id==14)rampScore(1);
        }else{
            if(id==8&&vx<0){
                static constexpr int values[]={250,500,750,1000};
                if(hurry){award(hurry*800,"HURRY UP",35);hurry=0;}
                else if(rightPrize==4){hurry=240*8;award(0,"HURRY UP LIT",35);}
                else award(values[rightPrize]*1000,"RIGHT PASS",35);
                loopTime=240*5;
            }
            if(id==9&&loopTime){loopTime=0;rightPrize=(rightPrize+1)%5;award(1000000,"LOOP",35);}
            if(id==12||id==13)rampScore(id-11);
        }
    }
    void tableSwitches(float oldX,float prevY){
        int u=int(x+.5f),v=int(y+.5f),ox=int(oldX+.5f),oy=int(prevY+.5f);
        if(!tilt&&(u!=ox||v!=oy)){
            for(int i=0;i<sensorCount[table];i++){
                auto &s=sensors[table][i];
                if(bool(s.upper)==bool(ride)&&s.contains(u,v)&&!s.contains(ox,oy)){
                    sensor(i);
                    if(trapTime||mode!=PLAY)return;
                }
            }
        }
        if(ride){
            if(y>=390&&vy>0){
                // The raised chute drops onto the lower return guide.
                // Absorb the ramp speed and let gravity roll the ball out.
                ride=0;vx=0;x=x<150?32:264;
                if(vy>45*pace)vy=45*pace;
            }
            else if(vy>0&&y>=entryY&&prevY<entryY&&x>=entryLeft&&x<=entryRight)ride=0;
            return;
        }
        if(vy>=0)return;
        auto enter=[&](int h,int left,int right,int which){
            if(prevY<h||y>=h||x<left||x>right)return false;
            entryLeft=left;entryRight=right;entryY=h;ride=which;visited=0;mechanical=30;return true;
        };
        if(table==1){if(!enter(178,29,55,1))enter(190,149,171,2);}
        if(table==2){if(!enter(200,49,64,1)&&!enter(200,84,98,2))enter(200,215,233,1);}
        if(table==3){if(!enter(106,54,74,1))enter(211,268,290,2);}
    }
    void tableLights(uint16_t *pal)const{
        auto c=(const uint16_t*)(library+palettes[table]);
        for(int i=0;i<256;i++)pal[i]=c[i&63];
        bool lamp[126]={},flash=age%96<48;
        auto bits=[&](int first,int count,int mask){
            for(int i=0;i<count;i++)lamp[first+i]=(mask>>i)&1;
        };
        bits(table==1?77:table==2?65:64,3,lanes);
        if(table==1){
            lamp[64]=miles>=5&&miles<10;lamp[65]=prize==1;lamp[66]=prize==3;
            lamp[67]=miles>=10;lamp[68]=sun;lamp[69]=prize==2;lamp[70]=sun&&flash;
            if(sun)lamp[71+age/16%6]=true;
            else if(spin&&timer)lamp[70+spin]=true;
            int target=arrow();
            if(target>=0)lamp[77+target]=laneTicks%96<48;
            bits(80,5,complete[0]?31:targets);bits(85,3,complete[1]?7:sideBank);
            lamp[88+progress]=lamp[93+stage]=true;
            if(feature)lamp[97+feature]=true;
            for(int i=0;i<6;i++)lamp[103+i]=mult>=i+2;
            lamp[109]=extra||save;
        }else if(table==2){
            lamp[64]=spin&16;
            bits(68,3,spin);bits(71,3,spin>>3);bits(74,3,complete[0]?7:sideBank);
            bits(77,3,bankFlash?7:targets);
            if(tour)lamp[83-tour]=true;
            lamp[83]=feature&1;lamp[95]=feature&2;
            for(int i=0;i<6;i++){
                lamp[89-i]=i<chart||(i==chart&&(feature&1)&&flash);
                lamp[107-i]=i<usa||(i==usa&&(feature&2)&&flash);
                lamp[109+i]=mult>=(i<3?2+i:2*i);
            }
            lamp[94-stage]=true;
            bits(96,3,complete[1]?7:sideBank>>3);bits(99,3,complete[2]?7:sideBank>>6);lamp[108]=extra||save;
        }else{
            bits(67,3,complete[1]?7:sideBank);bits(70,5,complete[0]?31:targets);bits(83,3,complete[2]?7:rip);
            lamp[75]=middle==2;lamp[76]=middle==1;lamp[77]=doubleBonus;lamp[78]=init==3;
            lamp[79]=init==3;lamp[80]=spin;
            lamp[81]=returnsLit?flash:inlane==1&&timer;lamp[82]=returnsLit?flash:inlane==2&&timer;
            if(feature)lamp[85+feature]=true;
            lamp[rightPrize==4?91:92+rightPrize]=true;
            lamp[96]=mult>=2;lamp[97]=mult>=4;lamp[98]=mult>=6;lamp[99]=mult>=8;lamp[100]=mult>=10;
            for(int i=0;i<5;i++){
                lamp[105-i]=midnight||i<progress||(flash&&i==progress);
                lamp[110-i]=midnight||i<stage||(flash&&i==stage);
            }
            lamp[111]=extra||save;
            for(int i=0;i<9;i++)lamp[112+i]=i<grave;
            lamp[121]=middle==3;lamp[122]=grave==9||multi;lamp[123]=init&&age%90<init*25;
            lamp[124]=loopTime||hurry;lamp[125]=hurry&&flash;
        }
        for(int j=64;j<64+lights[table];j++){
            bool on=mode==READY&&!charge?(age/18+j)%8<3:lamp[j];
            pal[j]=c[j+(on&&!tilt?lights[table]:0)];
        }
    }
