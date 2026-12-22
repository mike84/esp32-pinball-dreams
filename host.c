#include "esp_board.h"
#include "esp_touch.h"
#include "display.h"
#include "driver/i2s_std.h"
#include "driver/sdmmc_host.h"
#include "arcade_hw.h"
#include "esp_vfs_fat.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
extern void cabinetStart(void);
#include "rg_system.h"
#include "font8x8.h"
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
static rg_surface_t *canvas;
static uint16_t *strips[2];
static i2s_chan_handle_t dac;

void *rg_alloc(size_t n,int type){
    void *p=heap_caps_calloc(1,n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!p){printf("Allocation failed (%u bytes)\n",(unsigned)n);abort();}
    return p;
}
rg_surface_t *rg_surface_create(int w,int h,int fmt,int type){
    assert(w==320 && h==240);
    rg_surface_t *s=rg_alloc(sizeof(*s),type);
    *s=(rg_surface_t){w,h,w*2,fmt,rg_alloc(2*w*h,type)};
    return s;
}
void rg_display_submit(rg_surface_t *s,int flags){
    displaySetWindow(0,240);
    bool overlay=touchOverlayVisible();
    const uint16_t *src=s->data;
    for(int y=0;y<240;y+=8){
        if(y>=16)displayWaitOne();
        uint16_t *dst=strips[(y/8)&1];
        for(int j=0;j<8;j++){
            for(int i=0;i<320;i++)dst[j*320+i]=__builtin_bswap16(*src++);
            if(overlay)touchDrawOverlay(dst+j*320,y+j);
        }
        displaySendPixels(dst,2560,y==232);
    }
    displayWaitAll();
}
void rg_gui_set_surface(rg_surface_t *s){canvas=s;}
void rg_gui_draw_rect(int x,int y,int w,int h,int border,int line,int color){
    uint16_t *pixels=canvas->data;
    for(int j=y;j<y+h;j++)if((unsigned)j<240)
        for(int i=x;i<x+w;i++)if((unsigned)i<320)pixels[320*j+i]=color;
}
void rg_gui_draw_text(int x,int y,int w,const char *s,int fg,int bg,int flags){
    int n=strlen(s);
    if(bg>=0)rg_gui_draw_rect(x,y,w,10,0,0,bg);
    x+=(w-8*n)/2;
    uint16_t *pixels=canvas->data;
    for(int k=0;k<n;k++,x+=8){
        unsigned c=(unsigned char)s[k];
        for(int j=0;j<8;j++)for(int i=0;i<8;i++)
            if((unsigned)(x+i)<320 && (unsigned)(y+j)<240 && (font8x8_basic[c<128?c:'?'][j]&(1<<i)))
                pixels[(y+j)*320+x+i]=fg;
    }
}
static rg_surface_t *dialog;
int rg_gui_dialog(const char *name,const rg_gui_option_t *options,int row){
    int count=0;
    while(options[count].label)++count;
    if(!dialog)dialog=rg_surface_create(320,240,0,0);
    rg_gui_set_surface(dialog);
    rg_gui_draw_text(0,44,320,name,0xffe0,0,0);
    unsigned prev=rg_input_read_gamepad();
    for(;;){
        for(int i=0;i<count;i++)
            rg_gui_draw_text(0,88+20*i,320,options[i].label,0xffff,row==i?0x239f:0,0);
        rg_display_submit(dialog,0);
        unsigned key=rg_input_read_gamepad(), hit=key&~prev;
        prev=key;
        if(hit&RG_KEY_UP)row=(row+count-1)%count;
        if(hit&RG_KEY_DOWN)row=(row+1)%count;
        if(hit&RG_KEY_B)return RG_DIALOG_CANCELLED;
        if(hit&(RG_KEY_A|RG_KEY_START))return options[row].value;
        vTaskDelay(4);
    }
}
void rg_gui_alert(const char *name,const char *message){
    printf("%s - %s\n",name,message);
    if(!dialog)dialog=rg_surface_create(320,240,0,0);
    rg_gui_set_surface(dialog);
    rg_gui_draw_text(0,84,320,name,0xffe0,0,0);
    rg_gui_draw_text(0,112,320,message,0xffff,0,0);
    rg_display_submit(dialog,0);
    vTaskDelay(3500);
}
file_info_t rg_storage_stat(const char *path){
    struct stat st;
    return (file_info_t){stat(path,&st)==0?st.st_size:0};
}
void rg_storage_mkdir(const char *path){
    if(mkdir(path,0755) && errno!=EEXIST)printf("Cannot create %s\n",path);
}
bool rg_storage_read_file(const char *path,void **data,size_t *len,int flags){
    FILE *f=fopen(path,"rb");
    if(!f)return false;
    bool ok=fread(*data,1,*len,f)==*len;
    return fclose(f)==0 && ok;
}
bool rg_storage_write_file(const char *path,const void *data,size_t len,int flags){
    FILE *f=fopen(path,"wb");
    if(!f)return false;
    bool ok=fwrite(data,1,len,f)==len;
    return fclose(f)==0 && ok;
}
TaskHandle_t rg_task_create(const char *name,TaskFunction_t fn,void *arg,int stack,int pri,int core){
    TaskHandle_t id=NULL;
    return xTaskCreatePinnedToCore(fn,name,stack,arg,pri,&id,core)==pdPASS ? id : NULL;
}
void rg_audio_submit(rg_audio_frame_t *frames,int count){
    size_t done, bytes=count*sizeof(*frames);
    arcadeScale((int16_t*)frames,bytes);
    ESP_ERROR_CHECK(i2s_channel_write(dac,frames,bytes,&done,portMAX_DELAY));
}
void *pcmalloc(long n){return rg_alloc(n,MEM_SLOW);}
static void start_audio(int rate){
    i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&cfg,&dac,NULL));
    i2s_std_config_t fmt={
      .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(rate),
      .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),
      .gpio_cfg={.mclk=ARCADE_MCLK,.bclk=ARCADE_BCLK,.ws=ARCADE_WS,.dout=ARCADE_DOUT,.din=I2S_GPIO_UNUSED}
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(dac,&fmt));
    ESP_ERROR_CHECK(i2s_channel_enable(dac));
    boardAudioCodecInit();
}
extern void cabinet_pinball(const char *);
static void run(void *unused){
    start_audio(22050);
    cabinet_pinball("/card/roms/dos/Pinball Dreams.img");
    esp_restart();
}
static StaticTask_t task;
void app_main(void){
    boardInit();cabinetStart();
    displayInit();boardBacklightOn();
    for(int i=0;i<2;i++){
        strips[i]=heap_caps_malloc(320*8*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL);
        if(!strips[i])abort();
    }
    sdmmc_host_t host=SDMMC_HOST_DEFAULT();
    host.flags=SDMMC_HOST_FLAG_1BIT;
    sdmmc_slot_config_t s=SDMMC_SLOT_CONFIG_DEFAULT();
    s.width=1;s.clk=ARCADE_CLK;s.cmd=ARCADE_CMD;s.d0=ARCADE_D0;
    s.flags|=SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    esp_vfs_fat_sdmmc_mount_config_t cfg={.max_files=12};
    sdmmc_card_t *card;
    if(esp_vfs_fat_sdmmc_mount("/card",&host,&s,&cfg,&card)!=ESP_OK){rg_gui_alert("Storage","Cannot mount FAT32 microSD");esp_restart();}

    StackType_t *stack=heap_caps_malloc(65536,MALLOC_CAP_SPIRAM);
    if(!stack||!xTaskCreateStaticPinnedToCore(run,"game",65536,NULL,5,stack,&task,1))abort();
}
