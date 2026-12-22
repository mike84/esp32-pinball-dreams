// Bit 7 marks solid pixels, including thin rails and target faces.
// Cut through the two metal bridges where the ball passes underneath.
static bool solid(int x,int y){
    if(unsigned(x)>=320||y<0)return true;
    if(y>=512)return false;

    if(y>=34&&y<=64){
        if(x-y>=203&&x-y<=230&&x+y>=293&&x+y<=329)return false;
        if(x+y>=134&&x+y<=161&&x-y>=31&&x-y<=69)return false;
    }
    return data[512+y*320+x]&128;
}
static int material(int x,int y){
    if(y>=109&&y<=159&&x>=98&&x<=148)return 7;
    if(y>=158&&y<=208&&x>=157&&x<=207)return 8;
    if(y>=205&&y<=244&&x>=132&&x<=195)return 3;
    if(y>=225&&y<=275&&x>=244&&x<=275)return 4;
    if(y>=75&&y<=122&&x>=51&&x<=99&&x+y>=153)return 5;
    if(y>=84&&y<=184&&x>=263&&x<297)return 9;
    if(y>=228&&y<=316&&x<=11)return 10;
    if(y>=360&&y<=420&&((x>=51&&x<=79)||(x>=220&&x<=248)))return 2;
    if(y>=427&&y<=459&&((x>=22&&x<=86)||(x>=205&&x<=277)))return -1;
    return 0;
}
struct Surface {
    float nx,ny,depth;
    int kind;
};
// Nearest solid pixel gives penetration. Average nearby pixels to smooth
// the normal along staircase edges without cutting through a one-pixel wall.
static bool surface(float x,float y,Surface &s){
    int cx=int(x+.5f),cy=int(y+.5f),bx=0,by=0;
    float best=30.25f;
    for(int j=cy-5;j<=cy+5;j++){
        float dy=j-y;
        if(dy*dy>=best)continue;
        for(int i=cx-5;i<=cx+5;i++)if(solid(i,j)){
            float dx=i-x,d=dx*dx+dy*dy;
            if(d<best){best=d;bx=i;by=j;}
        }
    }
    if(best>=30.25f)return false;
    float nx=0,ny=0;
    for(int j=by-4;j<=by+4;j++)for(int i=bx-4;i<=bx+4;i++)if(solid(i,j)){
        float dx=x-i,dy=y-j,w=best+18-dx*dx-dy*dy;
        if(w>0){nx+=dx*w;ny+=dy*w;}
    }
    float len=sqrtf(nx*nx+ny*ny);
    if(len<.001f){nx=x-bx;ny=y-by;len=sqrtf(best);}
    if(len<.001f){nx=0;ny=-1;len=1;}
    s={nx/len,ny/len,5.5f-sqrtf(best),material(bx,by)};
    return true;
}
