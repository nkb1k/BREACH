// Five simulated desktop scenes. No capture of the user's windows or pointer.
#include "../mac/desktop_art.h"
#include <cstdio>
#include <cassert>
using Aim=Walk::Aim;
using M=Walk::M;
static constexpr int w=136,h=114;
static unsigned short pixels[h][w*5];
static void tile(int i,const Walk &s,double cx,double cy,int frame){
    auto rect=[i](int x,int y,int dx,int dy,unsigned short color){
        for(int v=std::max(y,0);v<std::min(y+dy,h);v++)
            for(int u=std::max(x,1);u<std::min(x+dx,w-1);u++)pixels[v][u+i*w]=color;
    };
    for(int y=0;y<h;y++)rect(1,y,w-2,1,(16+y/13)*2048+(36+y/7)*32+26);
    if(i<2){
        auto a=s.world.windows.front();
        int x=round((a.left-cx)*.5)+68,y=round((cy-a.top)*.5)+60;
        rect(x+1,y+3,154,180,0x71f0);
        rect(x,y,154,180,0x31cc);
        rect(x+1,y+1,152,10,0xf77e);
        rect(x+1,y+11,152,180,0xe71e);
        rect(x+1,y+11,27,180,0xc61c);
        for(int j=0;j<3;j++)rect(x+5+j*6,y+5,3,3,j==0?0xfacf:j==1?0xfe68:0x5dcf);
        for(int n=0;n<9;n++){
            rect(x+5,y+16+n*12,18,3,0x9cf6);
            rect(x+33,y+16+n*12,57+n%3*12,3,0xb5bc);
        }
    }else{
        rect(0,93,w,22,0x8c77);
        rect(0,92,w,1,0xef5f);
    }
    breach::Frame f;desktopFrame(f,s);
    int px=round(68+(s.x-cx)*.5),py=round(60+(cy-s.y)*.5);
    for(int y=14;y<102;y++)for(int x=36;x<124;x++)
        if(f.pixels[y][x])rect(px+x-80,py+y-80,1,1,f.pixels[y][x]);
    if(i==1||i==3){
        int x=round(68+(s.world.mx-cx)*.5),y=round(60+(cy-s.world.my)*.5);
        for(int n=0;n<14;n++){
            int r=n<10?n:4;
            rect(x-1,y+n-1,r+3,3,0xffff);
        }
        for(int n=0;n<14;n++)rect(x,y+n,n<10?n+1:5,1,0x1083);
    }
    rect(59,105,18,2,0x7391);
    rect(59,105,frame*18/90+1,2,0xffdc);
}
int main(){
    Walk walks[5];
    M targets[]={M::Perch,M::Hide,M::Snooze,M::Wave,M::Offer};
    double cx[5],cy[5];
    for(int i=0;i<5;++i){
        auto &s=walks[i];s.begin(37,1440,80,0,1,Aim(int(Aim::Company)+i));
        if(i==4)s.bring(0x5d4e6a38,4u<<24,3);
        s.world.windows={{17,180,70,1070,515}};
        s.world.pointer=true;s.world.mx=932;s.world.my=685;
        for(int j=0;s.mode!=targets[i]&&j<480;j++)s.tick(1./30,false);
        assert(s.mode==targets[i]);
        cx[i]=s.x+(i==0?36:i==1?58:i==3?36:0);
        cy[i]=s.y+(i==0?-12:i==1?0:32);
    }
    for(int n=0;n<90;n++){
        for(int i=0;i<5;i++){
            auto &s=walks[i];
            if(i==0){
                auto &a=s.world.windows.front();
                a.left=180+25*sin(n*.07);a.right=a.left+890;a.top=515+14*sin(n*.14);
            }
            if(i==1){s.world.mx=156+175*std::abs(cos(n*.042));s.world.my=s.y+12;}
            s.tick(1./30,false);tile(i,s,cx[i],cy[i],n);
        }
        fwrite(pixels,sizeof pixels,1,stdout);
    }
}
