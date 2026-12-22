// Ignition for the S3. Coordinates are in the DOS playfield's 320 x 512 space.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <atomic>
#include <stdint.h>

#include "font.h"
#ifndef PIN_HOST
#include "rg_system.h"
#include "esp_rom_crc.h"
#endif
namespace pin {
#include "pack.h"
struct Sensor {
    short left,right,top,bottom,upper;
    bool contains(int x,int y)const{return x>=left&&x<=right&&y>=top&&y<=bottom;}
};
#include "tables.h"
static constexpr const Sensor* sensors[]={nullptr,sensors1,sensors2,sensors3};
static constexpr int sensorCount[]={0,16,15,14};
static uint8_t *library;
static int table;
static constexpr int art[]={0,art1,art2,art3},masks[]={0,mask1,mask2,mask3};
static constexpr int palettes[]={0,pal1,pal2,pal3},lights[]={61,46,51,62};
static const char *const names[]={"IGNITION","STEEL WHEEL","BEAT BOX","NIGHTMARE"};
static std::atomic<int> musicTable{0};
static uint8_t *data;
static uint16_t *screen;
static constexpr int modOffset=512+320*512+11672;
enum {A=1,B=2,DOWN=4,LEFT=8,RIGHT=16,UP=32,START=64,RESET=128};
static float clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static std::atomic<int> cue{4},sound{0};
static std::atomic<bool> paused{false};
#include "tracker.h"
enum Mode {READY,PLAY,DRAIN,OVER};
#include "lamps.h"
static int batX(int i){return table?(i?206:90):(i?202:89);}
static int batY(){return table?470:459;}
#include "surface.h"
// Scale ball velocity and acceleration together so full plunges and
// flipper shots still reach the upper lanes. Controls stay on real time.
static constexpr float pace=.63f;
static constexpr float limitSpeed=1000*pace;
#ifdef PIN_HOST
static int sensorHits[4][16],bankHits[4][12];
#endif
struct Game {
    // Ignition's lane floor starts at row 486, and the other three
    // ball-centre maps stop at 481. A six-pixel ball rests at 480.
    static constexpr int restY=480, springTicks=6;
    Mode mode=READY;
    float x=309,y=restY,vx=0,vy=0,charge=0,bat[2]={},cam=288;
    int score=0,paid=0,ball=1,old=0,age=0,timer=0,hit=0,last=0,cool=0,save=0;
    int ramp=0,sun=0,fuel=0,mult=1,lanes=0,nudge=0,heat=0,tilt=0;
    int stuck=0;float anchorX=0,anchorY=0;
    const char *message="";
    bool shooter=true,saved=false;
    #include "rules.h"
    #include "events.h"
    void collide(float ax,float ay,float bx,float by,float rad,int kind,float swing=0){
        rad+=5;
        if((x<ax-rad&&x<bx-rad)||(x>ax+rad&&x>bx+rad)||
           (y<ay-rad&&y<by-rad)||(y>ay+rad&&y>by+rad))return;
        float dx=bx-ax,dy=by-ay,sq=dx*dx+dy*dy;
        float t=sq?clamp(((x-ax)*dx+(y-ay)*dy)/sq,0,1):0;
        float nx=x-ax-t*dx,ny=y-ay-t*dy;
        if(kind==1)rad-=2.5f*t;
        float dist=nx*nx+ny*ny;
        if(dist>=rad*rad||dist<0.00001f)return;
        dist=sqrtf(dist);nx/=dist;ny/=dist;
        x+=nx*(rad-dist+.015f);y+=ny*(rad-dist+.015f);
        rebound(nx,ny,kind,ny<0&&swing>0?swing*(.26f+.74f*t):0);
    }
    void rebound(float nx,float ny,int kind,float paddle){
        float speed=vx*nx+vy*ny;
        if(speed>=paddle)return;
        float bounce=-speed*(kind<0?.12f:kind==1?.28f:.60f)+paddle*1.45f;
        if(kind==7||kind==8||kind==2||kind==6){
            if(!tilt&&speed< -20&&(!cool||last!=kind)){
                float kick=kind==2?215:260;
                bounce=clamp(bounce+kick*pace,300*pace,590*pace);
            }
        }
        float push=bounce-speed;
        vx+=nx*push;vy+=ny*push;
        if(!shooter&&kind>=2&&speed< -20){if(table)strikeTarget(kind);else contact(kind);}
    }
    void ready(){
        x=309;y=restY;vx=vy=charge=0;shooter=true;mode=READY;
        laneTicks=claimedWarp=-1;
        ride=0;trapTime=0;loopTime=0;visited=0;activeLane=-1;heat=tilt=save=timer=stuck=age=0;cue=4;
    }
    void tick(int keys){
        int tap=keys&~old;old=keys;
        if(tap&START){
            if(mode==OVER){*this=Game{};old=keys;cue=4;return;}
            paused=!paused;
        }
        if(paused){
            if(tap&RESET){*this=Game{};old=keys;cue=4;paused=false;}
            return;
        }
        age++;
        if(timer)timer--;
        if(cool)cool--;
        if(hit)hit--;
        if(nudge)nudge--;
        if(heat)heat--;
        if(save)save--;
        if(celebrate)celebrate--;
        for(auto &ticks:complete)if(ticks)ticks--;
        if(bankFlash)bankFlash--;
        if(runFlash)runFlash--;
        if(passLock)passLock--;

        if(midnight)midnight--;
        if(hurry)hurry--;
        if(loopTime)loopTime--;
        if(switchWait)switchWait--;
        if(rampTime&&!--rampTime)ramp=0;
        if(mode==OVER)return;
        if(mode==DRAIN){
            if(age<300)return;
            if(locked){locked=multi=false;}
            else if(extra)extra--;
            else if(ball==3){mode=OVER;cue=3;return;}
            else ball++;
            saved=false;ready();return;
        }
        float swing[2];
        for(int i=0;i<2;i++){
            float prev=bat[i];
            int change=((keys&(1<<i))&&!tilt)?90:-63;
            bat[i]=clamp(prev+change*.001f,0,1);
            swing[i]=(bat[i]-prev)*(9300*pace);
            if((tap&(1<<i))&&!tilt)click=true;
        }
        if(mode==READY){
            cam=clamp(cam+4,0,288);
            if(keys&DOWN)charge=clamp(charge+.005f,0,1);
            else if(charge>0){mode=PLAY;age=0;mechanical=30;cue=14;}
            return;
        }
        if(shooter&&charge>0){
            if(age<springTicks)return;
            vy=-(790+360*charge)*pace;
            charge=0;
        }
        if(!shooter&&laneTicks>=0&&!tilt&&!trapTime)laneTicks++;
        if(!tilt){
            int end=table?2:3;
            if(tap&A)lanes=(lanes>>1)|((lanes&1)<<end);
            if(tap&B)lanes=((lanes<<1)&(table?7:15))|(lanes>>end);
        }

        if(trapTime){
            if(table){
                cam+=(clamp(y-110,0,288)-cam)*.06f;
                if(!--trapTime){vy=205;vx=0;mechanical=30;}
                return;
            }
            cam+=(45-cam)*.06f;
            if(!--trapTime){x=49;y=171;vx=112;vy=238;mechanical=30;}
            return;
        }
        if(!shooter&&!tilt&&!nudge&&(tap&(UP|LEFT|RIGHT))){
            vx+=pace*(tap&LEFT?-112:tap&RIGHT?112:0);vy-=pace*(tap&UP?138:52);
            nudge=40;heat+=205;
            if(heat>500){tilt=1;save=0;cue=26;}
        }
        vy+=3.9f*pace*pace;vx*=1-.0004f*pace;vy*=1-.0002f*pace;
        // Limit motion to 1.6 pixels per contact check. Recheck the
        // scenery after a moving flipper pushes the ball against a rail.
        int parts=1+int((fabsf(vx)+fabsf(vy))/(table?110:384));
        for(int part=1;part<=parts;part++){
            float oldX=x,prevY=y;
            x+=vx/(240*parts);y+=vy/(240*parts);
            if(shooter&&(table==3?x<270&&y<275:x<(table==1?278:243)&&y<95)){
                shooter=false;laneTicks=0;save=saved?0:1100;
                if(table&&!tilt)award(500,"LAUNCH",0);
            }
            if(!table&&!shooter&&x>242&&y<80)collide(250,55,275,34,1,0);
            if(shooter&&y>=restY&&vy>0){ready();return;}
            if(!table&&!shooter&&!tilt&&x>=36&&x<=53&&y>=152&&y<=167){
                capture();return;
            }
            if(y>420&&y<505)for(int i=0;i<2;i++){
                float pos=bat[i]-swing[i]/(9300*pace)*(parts-part)/parts;
                float ax=batX(i),h=17-34*pos,len=sqrtf(1600-h*h);
                collide(ax,batY(),ax+(i?-len:len),batY()+h,7,1,swing[i]);
            }
            if(table){
                rail(oldX,prevY);
                if(!shooter)tableSwitches(oldX,prevY);
                if(trapTime||mode!=PLAY)return;
                continue;
            }
            Surface s;
            for(int n=0;n<5;n++){
                if(!surface(x,y,s))break;
                if(n==4||s.depth>4.8f){
                    x=oldX;y=prevY;vx*=-.25f;vy*=-.25f;break;
                }
                x+=s.nx*(s.depth+.05f);y+=s.ny*(s.depth+.05f);
                rebound(s.nx,s.ny,s.kind,0);
            }
            if(!tilt&&!shooter)switches(prevY);

        }
        if(y>507||(table&&y>480&&(x<5||x>315))){
            if(save&&!tilt){saved=true;ready();message="BALL SAVED";timer=350;return;}
            if(locked){
                multi=false;mode=DRAIN;age=0;cue=30;mechanical=28;return;
            }
            paid=tilt?0:bonus*mult;score=(score+paid)%100000000;
            if(!hold||tilt){bonus=0;mult=1;}
            hold=false;miles=run=rampTime=ramp=midnight=hurry=0;mode=DRAIN;age=0;cue=30;mechanical=28;return;
        }
        if(!shooter){
            float v2=vx*vx+vy*vy;
            if(v2>limitSpeed*limitSpeed){float k=limitSpeed/sqrtf(v2);vx*=k;vy*=k;}
        }
        if(fabsf(x-anchorX)+fabsf(y-anchorY)>9){anchorX=x;anchorY=y;stuck=0;}
        else if(++stuck>480&&!(keys&(A|B))){vx=pace*(x>160?-100:100);vy=-245*pace;stuck=0;}
        float dest=clamp(y-113+clamp(vy*.06f,-55,55),0,288);
        cam+=clamp((dest-cam)*.065f,-3.5f,3.5f);
    }
};
} // namespace pin

namespace pin {
static Game g;
static constexpr int gold=0xfe66,ice=0x4eff,ink=0x0864,white=65535;
static void box(int x,int y,int w,int h,uint16_t c){
    for(int j=y;j<y+h;j++)if(unsigned(j)<240)
        for(int i=x;i<x+w;i++)if(unsigned(i)<320)screen[j*320+i]=c;
}
static void label(int cx,int y,const char *s,int color,int size=1){
    int x=cx-int(strlen(s))*4*size;
    for(;*s;s++,x+=8*size)
        for(int j=0;j<8;j++)for(int i=0;i<8;i++)
            if(glyph[*s-32][j]&(128>>i))box(x+i*size,y+j*size,size,size,color);
}
static void disc(int x,int y,int r,int c){
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)
        if(i*i+j*j<=r*r&&unsigned(x+i)<320&&unsigned(y+j)<240)
            screen[(y+j)*320+x+i]=c;
}
#include "scores.h"
static void render(){
    if(page!=GAME){menu();return;}
    int off=16-int(g.cam);
    auto bg=(table?library+art[table]:data+512)+int(g.cam)*320;
    uint16_t pal[256];if(table)g.tableLights(pal);else g.lamps(pal);
    auto dst=screen+5120;
    for(int i=0;i<320*224;i++)dst[i]=pal[bg[i]];
    auto bats=data+512+320*512;
    for(int i=0;i<2;i++){
        int frame=int(g.bat[i]*4+.5f),slot=i*5+frame;
        auto sp=bats+bats[slot*2]+256*bats[slot*2+1];
        int w=sp[0],h=sp[2];sp+=4;
        int x=batX(i)-(i?w-8:7),y=off+batY()-7-(frame>2?h-15:0);
        for(int j=0;j<h;j++)for(int k=0;k<w;k++){
            int c=*sp++;
            if(c&&unsigned(y+j)<240)screen[(y+j)*320+x+k]=colours[c];
        }
    }
    int x=int(g.x),y=int(g.y)+off;
    // The four recessed spring windows share rows 492..509.
    // Compress the coil against its fixed foot, then let it snap back.
    if(g.mode==READY||g.mode==PLAY){
        float pull=g.mode==READY?g.charge:g.charge*clamp(1-g.age/float(Game::springTicks),0,1);
        int top=off+492+int(10*pull+.5f),foot=off+509;
        box(303,top,11,1,white);
        box(303,top+1,11,1,0x9cd3);
        box(303,foot,11,1,0x94b2);
        for(int turn=0;turn<4;turn++){
            int h=foot-top-2;
            for(int i=0;i<9;i++){
                int row=top+2+(turn*9+8-i)*h/36;
                box(304+i,row,1,1,i<2?0xaa83:i<5?0xff95:i<8?gold:0xc386);
            }
        }
    }
    if(g.mode==READY||g.mode==PLAY){
        disc(x+2,y+2,6,0);disc(x,y,6,0x1884);disc(x,y,5,0x7432);
        disc(x,y-1,4,0xc69b);disc(x-1,y-2,2,white);box(x-2,y+3,5,1,0xaebf);
        // Hide the ball beneath the metal covers, keeping the rails opaque.
        if(table&&!g.ride&&g.y<412){
            for(int j=y-6;j<=y+8;j++)for(int i=x-6;i<=x+8;i++){
                int row=j-off;
                if(unsigned(i)>=320||unsigned(j-16)>=224||row>=412)continue;
                int c=library[art[table]+row*320+i];
                if(c&128)screen[j*320+i]=pal[c];
            }
        }
        if(!table&&g.y>=26&&g.y<=71){
            for(int j=y-6;j<=y+8;j++)for(int i=x-6;i<=x+8;i++){
                int row=j-off;
                if(unsigned(i)>=320||unsigned(j)>=240||row<34||row>64)continue;
                int c=data[512+row*320+i];
                if((c&128)&&!solid(i,row))screen[j*320+i]=pal[c];
            }
        }
    }
    box(0,0,320,16,ink);box(0,15,320,1,0x29ec);
    char line[40];snprintf(line,sizeof line,"BALL %d",g.ball);label(30,4,line,ice);
    snprintf(line,sizeof line,"%08d",g.score);label(155,4,line,gold);
    snprintf(line,sizeof line,"%dX",g.mult);label(301,4,line,ice);
    label(237,4,g.tilt?"TILT":g.save?"SAVE":g.mode==READY?"PULL":"",g.tilt?0xfa86:white);
    if(paused||g.mode==OVER){
        box(29,82,262,70,ink);box(29,82,262,2,gold);box(29,150,262,2,gold);
        label(160,94,paused?"PAUSED":"GAME OVER",gold,2);
        label(160,118,paused?"L/R OR A/B    STICK NUDGE":"START REPLAY    RESET TABLES",white);
        label(160,134,paused?"START RESUME    RESET TABLES":"HOLD RESET TO EXIT",ice);
    }else if(g.mode==READY||g.mode==DRAIN){
        box(47,29,226,31,ink);box(47,29,3,31,gold);
        label(160,34,g.mode==DRAIN?(g.locked?"LOCK RELEASE":g.extra?"EXTRA BALL":"BALL LOST"):g.timer?g.message:names[table],gold);
        if(g.mode==DRAIN&&g.paid&&!g.locked){
            snprintf(line,sizeof line,"BONUS +%d",g.paid);label(160,47,line,white);
        }else label(160,47,g.mode==DRAIN?"GET READY":g.charge?"RELEASE TO LAUNCH":"HOLD DOWN TO LAUNCH",white);
        if(g.charge)box(50,57,int(220*g.charge),3,ice);
    }else if(g.hurry&&!g.timer){
        snprintf(line,sizeof line,"HURRY %d",g.hurry*800);box(0,16,120,13,ink);label(60,19,line,gold);
    }else if(g.timer){
        int w=8*strlen(g.message)+8;box(0,16,w,13,ink);label(w/2,19,g.message,gold);
    }
}
#ifndef PIN_HOST
static void audio(void*){
    int16_t buf[256];rg_audio_frame_t stereo[256];
    for(;;){
        mix(buf);
        for(int i=0;i<256;i++)stereo[i]={buf[i],buf[i]};
        rg_audio_submit(stereo,256);
    }
}
static int buttons(){
    auto pad=rg_input_read_gamepad();
    if(page==GAME){
        if(pad&RG_KEY_L)pad|=RG_KEY_A;
        if(pad&RG_KEY_R)pad|=RG_KEY_B;
    }
    const int map[]={RG_KEY_A,RG_KEY_B,RG_KEY_DOWN,RG_KEY_LEFT,RG_KEY_RIGHT,RG_KEY_UP,RG_KEY_START,RG_KEY_MENU};
    int keys=0;
    for(int i=0;i<8;i++)if(pad&map[i])keys|=1<<i;
    return keys;
}
#endif
}
#ifndef PIN_HOST
extern "C" void cabinet_pinball(const char *path){
    using namespace pin;
    FILE *f=fopen(path,"rb");
    data=(uint8_t*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM);
    bool ok=f&&data&&fread(data,1,bytes,f)==bytes&&esp_rom_crc32_le(0,data,bytes)==checksum;
    if(f)fclose(f);
    library=(uint8_t*)heap_caps_malloc(extraBytes,MALLOC_CAP_SPIRAM);
    f=fopen("/card/roms/dos/pd-tables2.dat","rb");
    ok=ok&&library&&f&&fread(library,1,extraBytes,f)==extraBytes&&esp_rom_crc32_le(0,library,extraBytes)==extraCRC;
    if(f)fclose(f);
    loadScores();choose();
    auto frame=rg_surface_create(320,240,RG_PIXEL_565_LE,MEM_SLOW);
    if(!ok||!frame||!music()||!rg_task_create("pin_audio",audio,nullptr,6144,RG_TASK_PRIORITY_4,1)){
        rg_gui_alert("Pinball Dreams","Check game pack or memory");
        rg_system_exit();return;
    }
    screen=(uint16_t*)frame->data;
    rg_system_set_tick_rate(60);
    g.old=255;
    int64_t next=rg_system_timer(),draw=next;
    for(;;){
        int64_t now=rg_system_timer();
        if(now<next){rg_task_delay(1);continue;}
        if(now-next>100000)next=now;
        int keys=buttons();
        while(next<=now){update(keys);next+=4167;}
        if(now>=draw){
            rg_display_sync(true);
            render();
            rg_display_submit(frame,0);
            draw+=16667;
            if(draw<now)draw=now+4167;
        }
        rg_system_tick(0);
    }
}
#endif
