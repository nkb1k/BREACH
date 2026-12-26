#pragma once
#include "walk.h"

// All extra poses use the pet's existing RGB565 sprite and transparent key.
inline void desktopFrame(breach::Frame &f,const Walk &s){
    using M=Walk::M;
    breach::sprite(f,s.pose);
    auto dot=[&](int x,int y,unsigned c){
        if(unsigned(x)<breach::W && unsigned(y)<breach::H)f.pixels[y][x]=c;
    };
    constexpr unsigned ink=0x1084,rim=0x41cb,cream=0xff9b,pink=0xfc72;
    auto paw=[&](int x,int y){
        for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++){
            int r=i*i+j*j;
            if(r<=11)dot(x+i,y+j,r>7?rim:ink);
        }
        for(int i=-1;i<=1;i++){
            dot(x+2*i,y-1,cream);
            dot(x+i,y+1,pink);
        }
    };
    if(s.mode==M::Lift||s.mode==M::Seek){
        double u=s.mode==M::Lift?Walk::smooth((s.age-.4)/.95):0;
        int tx=80+int(round((s.pickX-s.x)*.5*(1-u)-19*u));
        int ty=80+int(round((s.y-s.pickY)*.5*(1-u)+5*u-76*u*(1-u)));
        breach::drawItem(f,tx,ty,s.prize,true);
    }else if(s.souvenir){
        // A borrowed keepsake is never a newly collected USB payload.
        double u=s.mode==M::Offer?Walk::smooth(std::min(s.age,6.-s.age)*1.4):0;
        int y=85+int(round(1.4*sin(s.pose.stride)-u*(14+2*sin(3*s.age))));
        int x=61-int(round(4*u));
        for(int i=0;i<12;++i){
            int a=y+(87-y)*i/12;
            dot(x+6+i,a,ink);dot(x+6+i,a+1,ink);
        }
        breach::drawItem(f,x,y,s.souvenir,u>.8);
        paw(x+6,y+4);
    }
    if(s.carrying){
        if(s.game==breach::Trip::Ball){
            for(int i=-5;i<=5;i++)for(int j=-5;j<=5;j++)
                if(i*i+j*j<=25)dot(65+i,85+j,i*i+j*j>18?ink:abs(j)<2?0xfe4d:0xf32a);
            dot(64,82,cream);
        }else{
            for(int i=-14;i<=14;i++)for(int j=-12;j<=12;j++)
                dot(62+i,81+j,abs(i)==14||abs(j)==12?ink:abs(i)<=2?0xfe4d:j<-6?cream:0xcbe9);
            paw(75,84);
        }
    }
    if(s.mode==M::Draw&&s.interest>0)paw(97,78+int(6*sin(s.age*5)));
    if(s.mode==M::Snooze && s.pose.nap>.75){
        for(int i=0;i<3;i++){
            double t=fmod(s.age*.36+i/3.,1.);
            int x=91+int(t*10),y=76-int(24*t);
            for(int j=0;j<4;j++){
                dot(x+j,y,cream);dot(x+3-j,y+j,cream);dot(x+j,y+3,cream);
            }
        }
    }
    if(s.mode==M::Wave){
        int d=int(s.heading),x=80+d*(16+int(round(4*sin(10*s.age))));
        int y=71+int(round(2*cos(10*s.age)));
        for(int i=0;i<14;i++){
            int a=x+(80+d*9-x)*i/14;
            dot(a,y+i,ink);dot(a+d,y+i,ink);
        }
        paw(x,y);
        for(int j=0;j<3;j++)dot(x+d*5,y-3+j,cream);
    }
    if(s.mode==M::Perch&&s.aim==Walk::Aim::Company&&s.age>.55){
        paw(72,94);paw(88,94);
    }
    if(s.mode==M::Hide){
        // Mask only our own pixels on the inside of the chosen window edge.
        for(auto &row:f.pixels)for(int x=0;x<breach::W;x++)
            if((s.x+2*(x-80)-s.hideEdge)*s.side<0)row[x]=0;
    }
}
