// Alternate two files so interrupted writes leave the previous ranking intact.
struct Entry {int score;char name[4];};
struct Book {uint32_t generation;Entry rows[4][5];uint32_t check;};
static Book book;
#ifndef PIN_HOST
static const char *scorePaths[]={"/card/roms/dos/pdreams-a.dat","/card/roms/dos/pdreams-b.dat"};
#else
static const char *scorePaths[]={"pc-a.tmp","pc-b.tmp"};
#endif
static uint32_t digest(const Book &b){
    uint32_t h=2166136261u;
    auto p=(const unsigned char*)&b;
    for(unsigned i=0;i<sizeof(Book)-4;i++)h=(h^p[i])*16777619u;
    return h;
}
static bool readBook(int slot,Book &b){
    auto f=fopen(scorePaths[slot],"rb");
    if(!f)return false;
    bool ok=fread(&b,1,sizeof b,f)==sizeof b&&b.check==digest(b);
    fclose(f);
    if(!ok)return false;
    for(auto &list:b.rows)for(auto &e:list){
        if(e.score<0||e.name[3])return false;
        if(e.score)for(int i=0;i<3;i++)if(e.name[i]<'A'||e.name[i]>'Z')return false;
    }
    return true;
}
static void loadScores(){
    book={};
    for(int i=0;i<2;i++){
        Book b;
        if(readBook(i,b)&&b.generation>book.generation)book=b;
    }
}
static int rankFor(int points){
    int i=0;while(i<5&&book.rows[table][i].score>=points)i++;
    return i;
}
static bool saveScore(int points,const char *initials){
    int index=rankFor(points);
    if(index==5)return false;
    Book next=book;
    auto list=next.rows[table];
    for(int i=4;i>index;i--)list[i]=list[i-1];
    list[index].score=points;memcpy(list[index].name,initials,4);
    int slot=++next.generation&1;
    next.check=digest(next);
    FILE *f=fopen(scorePaths[slot],"wb");
    if(!f)return false;
    bool ok=fwrite(&next,1,sizeof next,f)==sizeof next;
    Book check;
    if(fclose(f)||!ok||!readBook(slot,check)||memcmp(&check,&next,sizeof next))return false;
    book=next;return true;
}
enum Page {PICK,GAME,INITIALS,SCORES};
static Page page=PICK;
static int previous=255,cursor,held,highlight=-1;
static char initials[4]="AAA";
static bool saveFailed;
static void choose(){
    page=PICK;paused=false;musicTable=4;cue=4;highlight=-1;
}
static void newGame(int keys){
    paused=false;g=Game{};g.old=keys;page=GAME;musicTable=table;cue=4;
}
static void update(int keys){
    int tap=keys&~previous;
    held=keys&&previous==keys?held+1:0;previous=keys;
    if(page==GAME){
        if((tap&RESET)&&(paused||g.mode==READY||g.mode==OVER)){choose();return;}
        Mode before=g.mode;
        g.tick(keys);
        if(before!=OVER&&g.mode==OVER&&rankFor(g.score)<5){
            page=INITIALS;cursor=0;saveFailed=false;
        }
        return;
    }
    if(page==INITIALS){
        if(held>75&&held%20==0)tap|=keys&(UP|DOWN);
        if(tap&(LEFT|B))cursor=(cursor+2)%3;
        if(tap&RIGHT)cursor=(cursor+1)%3;
        if(tap&(UP|DOWN))initials[cursor]='A'+(initials[cursor]-'A'+(tap&UP?1:25))%26;
        if((tap&START)||((tap&A)&&cursor==2)){
            int rank=rankFor(g.score);
            if(saveScore(g.score,initials)){page=SCORES;highlight=rank;musicTable=4;cue=4;}
            else saveFailed=true;
        }else if(tap&A)cursor++;
        if(tap&RESET)choose();
        return;
    }
    if(tap&(UP|DOWN|LEFT|RIGHT)){
        table=(table+(tap&(UP|LEFT)?3:1))%4;
        highlight=-1;click=true;
    }
    if(tap&(A|START))newGame(keys);
    else if(tap&(B|RESET)){
        if(page==PICK)page=SCORES;
        else choose();
    }
}
static void menu(){
    box(0,0,320,240,ink);
    if(page==PICK){
        label(160,6,"PINBALL DREAMS",gold,2);
        for(int i=0;i<4;i++){
            int y=26+i*46;
            auto p=(const uint16_t*)(library+banner0+i*44*320*2);
            for(int j=0;j<320*44;j++){
                int c=p[j];screen[y*320+j]=c;
            }
            if(i==table){
                box(0,y,320,2,gold);box(0,y+42,320,2,gold);
                box(0,y,3,44,gold);box(317,y,3,44,gold);
            }
            box(3,y+2,18,11,ink);label(12,y+4,i==table?">":" ",gold);
        }
        label(160,214,names[table],gold);
        label(160,228,"UP/DOWN TABLE    A PLAY    B SCORES",ice);
        return;
    }
    label(160,13,names[table],gold,2);
    char line[36];
    if(page==INITIALS){
        label(160,53,"NEW HIGH SCORE",ice);
        snprintf(line,sizeof line,"%08d",g.score);label(160,76,line,white,2);
        for(int i=0;i<3;i++){
            box(78+i*58,114,48,48,i==cursor?gold:0x2209);
            char c[]={initials[i],0};label(102+i*58,127,c,i==cursor?ink:white,3);
        }
        label(160,179,saveFailed?"WRITE FAILED   START TO RETRY":"UP/DOWN LETTER   LEFT/RIGHT MOVE",gold);
        label(160,208,"A NEXT   START SAVE   RESET SKIP",ice);
    }else{
        label(160,44,"LOCAL HIGH SCORES",ice);
        for(int i=0;i<5;i++){
            auto &e=book.rows[table][i];
            snprintf(line,sizeof line,"%d  %s  %08d",i+1,e.score?e.name:"---",e.score);
            label(160,68+27*i,line,i==highlight?gold:white,2);
        }
        label(160,219,"L/R TABLE    A PLAY    B BACK",ice);
    }
}
