// Four-channel PAL MOD replay for level1.mod. 16.16 sample positions.
struct Sample {const int8_t *pcm;unsigned length,start,loop;int volume,tune;};
static Sample banks[5][32];
static int currentTrack=-1;
static const uint8_t *mod;
static int be(const uint8_t *p){return p[0]*256+p[1];}
static bool music(){
    const int starts[]={0,song1,song2,song3,song4,banner0};
    for(int t=0;t<5;t++){
    mod=t?library+starts[t]:data+modOffset;
    int patterns=0;
    for(int j=0;j<mod[950];j++)if(mod[952+j]>=patterns)patterns=mod[952+j]+1;
    int off=1084+patterns*1024;
    for(int i=1;i<=31;i++){
        auto h=mod+42+30*(i-1);
        auto &s=banks[t][i];
        s.pcm=(const int8_t*)(mod+off);s.length=2*be(h);off+=s.length;
        s.start=2*be(h+4);s.loop=2*be(h+6);
        if(s.loop<=2||s.loop+s.start>s.length)s.loop=0;
        s.volume=h[3];s.tune=h[2];
    }
    if(off!=(t?starts[t+1]-starts[t]:bytes-modOffset))return false;
    }
    mod=data+modOffset;return true;
}
struct Voice {
    Sample *instrument,*playing;
    unsigned index,step;
    int period,goal,volume,fx,arg,porta,wave,vib;
    void note(const uint8_t *p,Sample *bank){
        int id=(p[0]&240)+(p[2]>>4);
        fx=p[2]&15;arg=p[3];
        if(id){instrument=bank+id;volume=instrument->volume;}
        int pitch=be(p)&4095;
        if(pitch){
            if(fx==3)goal=pitch;
            else {period=pitch;playing=instrument;index=wave=0;}
        }
        if(fx==3&&arg)porta=arg;
        if(fx==4&&arg)vib=arg;
        if(fx==12)volume=arg;
    }
    void update(int tick){
        if(tick)switch(fx){
        case 1:period-=arg;break;
        case 2:period+=arg;break;
        case 3:period+=int(clamp(goal-period,-porta,porta));break;
        case 4:wave=(wave+(vib>>4))%64;break;
        case 10:volume+=arg>=16?arg>>4:-arg;break;
        case 14:if((arg>>4)==9&&(arg&15)&&tick%(arg&15)==0)index=0;break;
        }
        volume=int(clamp(volume,0,64));
        period=int(clamp(period,56,1712));
        float value=period;
        if(fx==4&&tick)value+=sinf(wave*.09817477f)*(vib&15)*2;
        if(!fx&&arg)value*=powf(.94387431f,tick%3==1?arg>>4:tick%3==2?arg&15:0);
        step=unsigned(10541361.f/value*(playing&&playing->tune?1.0293f:1.f));
    }
    int sample(){
        if(!playing)return 0;
        if((index>>16)>=playing->length){
            if(!playing->loop){playing=nullptr;return 0;}
            unsigned base=playing->start<<16;
            index=base+(index-base)%(playing->loop<<16);
        }
        int v=playing->pcm[index>>16]*volume;index+=step;
        return v;
    }
};
// Run the short DOS cue patterns once on their own channels. Their
// self-jump marks the end of the cue, not a request to loop forever.
struct Track {
    Voice voice[4];
    int order,row,tickNo,speed,remain;
    bool active;
    void start(int pos){
        memset(voice,0,sizeof voice);
        order=pos;row=tickNo=remain=0;speed=6;active=true;
    }
    void advance(bool once){
        if(!tickNo){
            int jump=-1;
            auto src=once?data+modOffset:mod;
            if(order>=src[950])order=0;
            auto p=src+1084+src[952+order]*1024+row*16;
            for(auto &v:voice){
                v.note(p,banks[once?0:currentTrack]);p+=4;
                if(v.fx==15)speed=v.arg;
                if(v.fx==11)jump=v.arg;
            }
            if(jump>=0){
                if(once){active=false;return;}
                order=jump;row=0;
            }else if(++row==64){row=0;order=(order+1)%src[950];}
        }
        for(auto &v:voice)v.update(tickNo);
        tickNo=(tickNo+1)%speed;remain=441;
    }
    int sample(bool once){
        if(!active)return 0;
        if(!remain)advance(once);
        if(!active)return 0;
        remain--;
        int v=0;
        for(auto &c:voice)v+=c.sample();
        return v;
    }
};
static Track theme,jingle;
static Voice impact,flipper;
static std::atomic<bool> click{false};
static std::atomic<int> mechanical{0};
static void mix(int16_t *samples){
    static int low;
    int pos=cue.exchange(-1);
    int t=musicTable.load();
    static constexpr int offsets[]={0,song1,song2,song3,song4};
    static constexpr int idle[]={4,2,5,10,0},play[]={14,13,1,1,0};
    if(t!=currentTrack){
        mod=t?library+offsets[t]:data+modOffset;
        currentTrack=t;
        if(pos<0)pos=4;
        impact.playing=nullptr;
    }
    if(pos>=0){
        theme.start(t?(pos==14?play[t]:idle[t]):pos);
        jingle.active=false;
    }
    if(paused){memset(samples,0,512);return;}
    int fx=sound.exchange(0);
    if(fx)jingle.start(fx);
    if(click.exchange(false)){
        flipper.playing=banks[0]+25;flipper.index=300u<<16;
        flipper.step=50000;flipper.volume=80;
    }
    int id=mechanical.exchange(0);
    if(id){
        impact.playing=banks[currentTrack<4?currentTrack:0]+id;impact.index=0;
        impact.step=id==30?38000:49000;
        impact.volume=id==18?37:56;
    }
    for(int i=0;i<256;i++){
        int backing=theme.sample(false);
        int v=(jingle.active?backing/2:backing)+jingle.sample(true)+impact.sample()+flipper.sample();
        low+=(v-low)*3/4;
        samples[i]=low>32767?32767:low< -32768?-32768:low;
    }
}
