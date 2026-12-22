// Ignition rules and lamp channels. Included inside Game.
    int bankFlash=0,runFlash=0,lastFace=0,light=0,red=0,pair=0,letters=0,planet=0,trapValue=0,trapTime=0;
    int rampTime=0,lightPrize=0,sunPrize=0,extra=0,bonus=0,celebrate=0;
    int inlane=0,passLock=0,activeLane=-1,entrySide=0;
    // Time the rollover opportunities from the shooter exit. The blink
    // only affects drawing, never whether a crossing earns its award.
    int laneTicks=-1,claimedWarp=-1;
    static constexpr int warpPeriod=4*240;
    int warpTarget()const{
        if(mode!=PLAY||shooter||tilt||laneTicks<0)return -1;
        int turn=laneTicks/warpPeriod;
        if(turn==claimedWarp||(turn>0&&laneTicks%warpPeriod>=240))return -1;
        return turn%4;
    }
    bool hold=false,doubleBonus=false,scoreBonus=false;
    void award(int pts,const char *s,int fx){
        score=(score+pts)%100000000;message=s;timer=210;if(fx)sound=fx;
        if(pts>=50000)celebrate=85;
    }
    void multiplier(bool skill=false){
        if(mult==8)award(1000000,"ONE MILLION",35);
        else{mult+=mult>=4?2:1;award(0,skill?"WARP BONUS":"MULTIPLIER",27);}
    }
    void contact(int kind){
        if(!kind||tilt)return;
        int face=kind==9?int((y-84)/20):kind==10?int((y-229)/22):
            kind==3?int((x-134+(y-211)*.5f)/22):kind==5?(x-y> -20):0;
        if(last==kind&&face==lastFace&&cool)return;
        lastFace=face;
        if(kind==2||kind==7||kind==8)mechanical=29;
        hit=32;last=kind;cool=22;
        if(kind==7||kind==8)award(500,"BUMPER",0);
        else if(kind==2)award(100,"SLING",0);
        else if(kind==3){
            int index=int(clamp((x-134+(y-211)*.5f)/22,0,2));
            red|=1<<index;award(1000,"RED TARGET",43);
            if(red==7&&letters<8){
                bankFlash=96;red=0;letters++;award(10000,letters==8?"JACKPOT LIT":"IGNITION",34);
            }
        }else if(kind==4)award(500,"SUN TARGET",45);
        else if(kind==5){
            int bit=x-y> -20?1:2;
            if(!(pair&bit)){pair|=bit;award(50000,"500 TARGET",43);}
            if(pair==3)pair=0;
        }else if(kind==9){
            light|=1<<int(clamp((y-84)/20,0,4));
            award(1000,light==31?"LIGHT READY":"LIGHT",34);
        }else if(kind==10){
            fuel|=1<<int(clamp((y-229)/22,0,3));
            award(1000,fuel==15?"FUEL READY":"FUEL",46);
        }else award(1000,"BOOST",0);
    }
    void passage(){
        static constexpr int values[]={25,50,100,250,500,750,1000};
        award(values[ramp]*1000,"LEFT PASS",1);
        if(ramp<6)ramp++;
        rampTime=20*240;
        if(fuel==15){grow();fuel=0;multiplier();if(++planet==9){planet=0;doubleBonus=true;}}
        if(light==31&&lightPrize){
            award(lightPrize*5000000,lightPrize==1?"5 MILLION":"10 MILLION",35);
            light=0;lightPrize=3-lightPrize;
        }
    }
    void sunRun(){
        award(10000,"SUN RUN",45);
        if(doubleBonus){bonus=bonus<5000000?bonus*2:10000000;doubleBonus=false;}
        if(++sun==3){
            sun=0;runFlash=96;
            if(!sunPrize){hold=true;award(0,"HOLD BONUS",34);}
            else if(sunPrize==1){scoreBonus=true;award(0,"SCORE BONUS",34);}
            else {doubleBonus=true;award(0,"DOUBLE BONUS",34);}
            sunPrize=sunPrize==2?1:sunPrize+1;
        }
    }
    void capture(){
        static constexpr int values[]={100,250,500,1000};
        award(values[trapValue]*1000,"BALL TRAP",37);trapValue=(trapValue+1)%4;
        if(scoreBonus){award(bonus*mult,"SCORE BONUS",42);scoreBonus=false;}
        if(light==31&&!lightPrize){extra++;light=0;lightPrize=1;award(0,"EXTRA BALL",29);}
        if(letters==8){letters=red=0;award(4000000+jackpot,"JACKPOT",32);jackpot=1000000;}
        x=44;y=161;vx=vy=0;trapTime=175;
    }
    void switches(float prevY){
        int lane=int((x-117)/33);
        if(x<117||lane>=4||fabsf(x-(135+32*lane))>11)activeLane=-1;
        else{
            float center=(lane==0||lane==3)?56:65;
            int side=y<=center-6?-1:y>=center+6?1:0;
            if(activeLane!=lane){activeLane=lane;entrySide=0;}
            if(side){
                if(entrySide==-side){
                    lanes|=1<<lane;award(1000,"WARP",46);
                    bool skill=lane==warpTarget();
                    if(lanes==15||skill){
                        if(skill)claimedWarp=laneTicks/warpPeriod;
                        lanes=0;multiplier(skill);
                    }
                }
                entrySide=side;
            }
        }
        if(!passLock&&((prevY<110)!=(y<110))&&x<52){passage();passLock=100;}
        if(!passLock&&prevY>=247&&y<247&&x>261){sunRun();passLock=100;}
        if(prevY<411&&y>=411&&(x<19||x>280)){inlane=0;award(10000,"OUTLANE",0);}
        if(prevY<396&&y>=396&&((x>=24&&x<48)||(x>251&&x<=275))){
            inlane=x<48?115:116;if(bonus<10000000)bonus+=5000;award(5000,"RETURN",0);
        }
    }
    void lamps(uint16_t *pal)const{
        for(int i=0;i<256;i++)pal[i]=colours[i&63];
        bool flash=age%100<50;
        auto set=[&](int id,bool on){
            bool show=on;
            if((mode==READY&&!charge)||mode==OVER)show=((age/18+id)%9)<3;
            else if(celebrate)show=celebrate%36<18||on;
            pal[id]=colours[id+(show&&!tilt?61:0)];
        };
        for(int i=0;i<5;i++){
            set(64+i,mult>=(i<3?i+2:i*2));set(73+i,light&(1<<i));
        }
        for(int i=0;i<4;i++){
            set(69+i,i==warpTarget()?laneTicks%100<50:bool(lanes&(1<<i)));
            set(80+i,i==trapValue);set(90+i,fuel&(1<<i));
        }
        for(int i=0;i<3;i++){set(84+i,bankFlash||(red&(1<<i)));set(87+i,runFlash||sun>i);}
        for(int i=0;i<2;i++){set(78+i,!(pair&(1<<i)));set(113+i,hit&&last==2&&(i?x>150:x<150));set(115+i,timer&&inlane==115+i);}
        set(94,light==31&&!lightPrize&&flash);set(95,letters==8&&flash);set(96,scoreBonus);
        set(97,fuel==15&&flash);set(98,light==31&&lightPrize==2);set(99,light==31&&lightPrize==1);
        set(100,fuel==15);
        for(int i=0;i<8;i++)set(101+i,i<letters||(i==letters&&flash));
        set(109,hold||sunPrize==0);set(110,doubleBonus||sunPrize==2);set(111,scoreBonus||sunPrize==1);set(112,hold);
        set(117,extra||save);for(int i=0;i<7;i++)set(118+i,i==ramp);
    }
