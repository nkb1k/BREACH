#include "breach.h"
#include "floor_view.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace breach {
namespace {
using std::min;
using std::max;
constexpr Color rgb(unsigned c) {
    return ((c>>8)&0xf800) | ((c>>5)&0x07e0) | ((c>>3)&31);
}
constexpr Color ink=rgb(0x12101f), fur=rgb(0x26213c), rim=rgb(0x41385a),
    pearl=rgb(0xffefbf), metal=rgb(0x27284b), deep=rgb(0x171932);
constexpr float tau=6.2831853f;
int R(float v){return int(floorf(v+0.5f));}
float ease(float t,float start,float end){
    float u=std::clamp((t-start)/(end-start),0.f,1.f);
    return u*u*(3-2*u);
}
struct Art {
    Frame &f;
    View v{};
    Offset origin{};
    int zoom=256;
    void at(Offset offset){origin=offset;zoom=256;}
    void plane(float z){
        FloorView floor(v,z);
        zoom=R(floor.scale*256);
        origin={R(floor.center)-scaled(80),R(floor.feet)-scaled(95)};
    }
    int scaled(int i)const{return (i*zoom+128)>>8;}
    void px(int x,int y,Color c){
        if(zoom!=256){rect(x,y,1,1,c);return;}
        x+=origin.x;y+=origin.y;
        if(unsigned(x)<W && unsigned(y)<H) f.pixels[y][x]=c;
    }
    void rect(int x,int y,int w,int h,Color c){
        if(zoom!=256){
            if(w<1||h<1)return;
            w=max(1,scaled(x+w)-scaled(x));h=max(1,scaled(y+h)-scaled(y));
            x=scaled(x);y=scaled(y);
        }
        x+=origin.x;y+=origin.y;
        for(int j=max(0,y);j<min(H,y+h);++j)
            for(int i=max(0,x);i<min(W,x+w);++i) f.pixels[j][i]=c;
    }
    void line(int x,int y,int a,int b,Color c){
        const int dx=abs(a-x),dy=-abs(b-y),sx=x<a?1:-1,sy=y<b?1:-1;
        int err=dx+dy;
        for(;;){
            px(x,y,c);
            if(x==a && y==b)break;
            int e=2*err;
            if(e>=dy){err+=dy;x+=sx;}
            if(e<=dx){err+=dx;y+=sy;}
        }
    }
    void oval(int x,int y,int rx,int ry,Color c){
        for(int j=-ry;j<=ry;j++){
            int w=R(rx*sqrtf(max(0.f,1.f-float(j*j)/(ry*ry))));
            rect(x-w,y+j,w*2+1,1,c);
        }
    }
    Color paintFor(unsigned code){
        constexpr Color paint[]={rgb(0x57c8ff),rgb(0xff9689),rgb(0x83e6b2),rgb(0xc29bf9),
            rgb(0xffc065),rgb(0xf490c7),rgb(0x83abfb),rgb(0x56d9d4)};
        return paint[code&7];
    }
    void item(int x,int y,unsigned code,bool sparkle){
        if(!Keepsakes::valid(code))return;
        Color c=paintFor(code),gold=rgb(0xffc65e),shade=rgb(0x4b385c);
        int a=x-7,b=y-6;
        auto box=[&](int i,int j,int w,int h,Color k){rect(a+i,b+j,w,h,k);};
        switch(code>>4){
        case 1: // Framed landscape
            box(0,0,15,13,ink);box(1,1,13,11,pearl);box(2,2,11,8,c);
            box((code&8)?4:9,3,2,2,gold);
            for(int k=0;k<11;k++){
                int h=std::max(0,5-std::min(abs(3-k),abs(8-k)+1));
                box(k+2,10-h,1,h,k<6?shade:metal);
            }
            box(6,10,3,1,gold);break;
        case 2: // Clapperboard
            box(0,3,15,10,ink);box(1,6,13,6,c);
            for(int i=0;i<4;i++){
                box(1+3*i,4,2,1,pearl);box(2+3*i,3,2,1,pearl);
                box(3*i,2-i/2,3,2,ink);box(3*i,2-i/2,1,1,pearl);
            }
            box(6,7,1,4,ink);box(7,8,2,2,ink);break;
        case 3: // File box
            box(0,1,7,5,ink);box(0,3,15,10,ink);box(1,2,5,4,c);
            box(1,4,13,8,c);box(1,5,13,2,pearl);box(5,8,5,3,shade);box(6,9,3,1,pearl);break;
        case 4: // Bound book
            box(1,0,13,13,ink);box(2,1,11,9,c);box(3,1,1,9,shade);
            box(6,3,5,3,pearl);box(7,4,3,1,shade);box(3,10,10,2,pearl);break;
        case 5: // Parcel
            box(1,2,13,11,ink);box(2,3,11,9,c);box(0,2,15,4,ink);box(1,3,13,2,c);
            box(6,3,3,9,gold);box(4,0,2,3,pearl);box(9,0,2,3,pearl);box(6,1,3,2,gold);break;
        case 6: // Gamepad. Leave the raised grips resting on the shelf.
            box(2,2,11,8,ink);box(1,3,13,8,ink);
            for(int k:{0,10}){
                box(k,6,5,7,ink);box(k+1,6,3,6,c);
                box(k+1,11,3,1,shade);
            }
            box(2,4,11,5,c);box(3,3,9,1,pearl);box(1,6,13,3,c);
            box(3,5,1,3,ink);box(2,6,3,1,ink);box(6,7,3,1,shade);
            box(10,6,2,2,rgb(0xd83858));box(12,4,1,2,gold);break;
        case 7: // Gramophone record
            oval(x,y,6,6,ink);oval(x,y,4,4,shade);oval(x,y,3,3,ink);oval(x,y,2,2,c);
            px(x,y,pearl);box(3,2,2,1,pearl);break;
        default: // Glass jar of starlight
            box(4,0,7,3,ink);box(5,1,5,2,gold);box(2,3,11,10,ink);box(3,4,9,8,c);
            box(5,7,5,1,pearl);box(7,5,1,5,pearl);break;
        }
        if(sparkle){rect(x+7,y-8,5,1,pearl);rect(x+9,y-10,1,5,pearl);px(x-9,y+2,gold);}
    }
    void shelf(const Life &s){
        auto &loot=s.loot;
        if(!loot.shelf)return;
        // Suspend the shelf from the ceiling. Foreshortening varies with the view.
        for(int x:{66,134}){
            int u=x+(v.back.x-v.rack.x)/2;
            int y=std::min(30,15+v.back.y-v.rack.y);
            line(u,y,x,32,metal);rect(u-1,y,3,2,rim);px(u,y,pearl);
        }
        // Projecting shelf casts a shadow toward the rear and has a visible underside.
        int bx=(v.back.x-v.rack.x)/2,by=(v.back.y+7-v.rack.y)/2;
        rect(65+bx,35+by,71,4,rgb(0x11152e));
        for(int j=0;j<4;j++)rect(65+bx*j/4,34+j,71,1,j==3?ink:rgb(0x714760));
        rect(65,32,71,4,ink);rect(66,32,69,2,rgb(0xc98768));
        rect(71,36,3,3,metal);rect(127,36,3,3,metal);
        for(int i=0;i<4;i++){
            unsigned code=(loot.shelf>>(i*8))&255;
            if(i==0 && loot.toss>0)continue;
            if((s.scene(Scene::Show)||s.scene(Scene::Loss))&&s.arrived>0&&code==s.home.play.shown)continue;
            if(s.object() && s.slot==i && s.arrived>0){
                rect(70+17*s.rack(i),32,11,1,pearl);
                continue;
            }
            item(75+17*s.rack(i),25,code,false);
            if(code && (code>>4)==s.memory.favourite()){
                int cx=75+s.rack(i)*17,cy=13+R(sinf(s.clock*3));
                rect(cx-2,cy,5,1,pearl);rect(cx,cy-2,1,5,pearl);
                px(cx,cy,rgb(0xffaa59));
            }
        }
    }
    void pastime(const Life &s,int cx,int cy);
    void heard(const Life &s){
        if(s.speakerLevel>=0){
            Color c=s.singing?pearl:s.speakerLevel?rgb(0xbaade1):rgb(0xe28990);
            rect(5,106,16,10,deep);
            rect(7,109,4,4,c);
            for(int i=0;i<4;i++)rect(9+i,109-i,1,4+2*i,c);
            if(s.speakerLevel==0){line(15,109,19,113,c);line(15,113,19,109,c);}
            else {
                rect(15,109,1,4,c);
                if(s.speakerLevel==2){rect(18,109,1,4,c);px(17,108,c);px(17,113,c);}
            }
        }
    }
    void signals(const Life &s){
        at(v.window());
        if(s.mic){
            Color c=s.mic>0?rgb(0x83e6b2):rgb(0xff988e);
            rect(38,28,7,10,deep);
            rect(40,29,3,5,c);
            rect(38,32,1,3,c);rect(44,32,1,3,c);
            rect(39,35,5,1,c);rect(41,36,1,2,c);
            if(s.mic<0)line(37,28,45,37,c);
        }
        plane(s.z);
        if(s.reply==Reply::None)return;
        // Keep speech clear of the antenna, shelf and the return seam.
        int side=s.x>94?-1:1;
        int x=R(s.x)+side*34,y=54-R(2*sinf(s.reaction*5));
        rect(x-10,y-7,21,15,ink);rect(x-8,y-9,17,19,ink);
        rect(x-9,y-6,19,13,pearl);rect(x-7,y-8,15,17,pearl);
        for(int i=0;i<5;i++)rect(x-side*(4+i)-2,y+7+i,5-i,1,pearl);
        constexpr unsigned char icons[][7]={
            {},{0,62,4,8,16,62,0},{0,0,0,85,0,0,0},
            {28,34,2,12,8,0,8},{8,8,42,28,42,8,8},
            {0,54,127,127,62,28,8},{8,8,8,8,8,0,8}
        };
        auto &glyph=icons[int(s.reply)];
        for(int j=0;j<7;j++)for(int i=0;i<7;i++)
            if(glyph[j]&(64>>i))px(x+i-3,y+j-3,s.reply==Reply::Cuddle?rgb(0xe44a63):deep);
    }
    void cargo(const Life &s){
        auto &loot=s.loot;
        if(loot.carry){
            int x=R(s.x)-19,y=85+R(1.4f*sinf(s.stride));
            line(x+6,y+1,x+12,y+4,ink);line(x+6,y+2,x+12,y+5,ink);
            item(x,y,loot.carry,false);
        }
        if(loot.toss>0){
            float t=1-loot.toss,u=std::min(1.f,t*1.45f);
            item(R(91-16*u+(v.rack.x-v.walk().x)*u),R(85-60*u-84*u*(1-u)+(v.rack.y-v.walk().y)*u),loot.shelf&255,t<.9f);
        }
    }
    // Combine only the retained file-type motifs. No desktop bitmap on the board.
    static Color mix(Color a,Color b,int k){
        auto channel=[&](int shift,int mask){
            return ((((a>>shift)&mask)*(8-k)+((b>>shift)&mask)*k)/8)<<shift;
        };
        return Color(channel(11,31)|channel(5,63)|channel(0,31));
    }
    Color accent(const Life &s){
        return s.studio.hue?paintFor(s.studio.hue-1):rgb(0xe3a074);
    }
    // Project both ends of each span independently. Tops are rasterized
    // by row, vertical sides by column, including edge-on one-pixel faces.
    void span(Offset a,Offset b,Offset c,Offset d,Color color,bool vertical=false){
        if(vertical){for(auto p:{&a,&b,&c,&d})std::swap(p->x,p->y);}
        int n=abs(c.y-a.y),step=c.y<a.y?-1:1;
        for(int i=0;i<=n;i++){
            int x=n?a.x+(c.x-a.x)*i/n:a.x;
            int end=n?b.x+(d.x-b.x)*i/n:b.x;
            int y=a.y+i*step;
            if(x>end)std::swap(x,end);
            if(vertical)rect(y,x,1,end-x+1,color);
            else rect(x,y,end-x+1,1,color);
        }
    }
    void edge(Offset a,Offset b,Color c){line(a.x,a.y,b.x,b.y,c);}
    void surface(float l,float r,float back,float front,float h,Color c){
        at({});
        span(v.point(l,back,h),v.point(r,back,h),v.point(l,front,h),v.point(r,front,h),c);
    }
    void solid(float l,float r,float back,float front,float base,float h,
               Color face,Color top,Color side){
        at({});
        Offset tl=v.point(l,back,h),tr=v.point(r,back,h);
        Offset a=v.point(l,front,h),b=v.point(r,front,h);
        Offset c=v.point(l,front,base),d=v.point(r,front,base);
        for(int i=0;i<2;i++){
            Offset high=i?tr:tl,nearHigh=i?b:a,nearLow=i?d:c;
            if(i?high.x<=nearHigh.x:high.x>=nearHigh.x)continue;
            auto low=v.point(i?r:l,back,base);
            span(high,low,nearHigh,nearLow,side,true);
            edge(high,low,ink);edge(low,nearLow,ink);
        }
        span(tl,tr,a,b,top);
        edge(tl,tr,ink);edge(tl,a,ink);edge(tr,b,ink);
        rect(a.x,a.y,b.x-a.x+1,c.y-a.y+1,face);
        edge(a,c,ink);edge(b,d,ink);edge(c,d,ink);
        edge(a,b,mix(top,pearl,3));
    }
    void contact(float l,float r,float back,float front){
        surface(l-1,r+1,back,front+1.5f,0,rgb(0x443951));
        surface(l,r,back,front+.6f,0,metal);
    }
    void rug(const Life &s){
        if(!s.studio.hue&&!s.loot.shelf)return;
        Color c=accent(s),wool=mix(rim,c,3);
        surface(65,115,93,104,0,ink);
        surface(66,114,94,103,0,c);
        surface(67,113,95,102,0,wool);
        for(int i=66;i<=114;i+=4)edge(v.point(i,104),v.point(i,106),mix(c,ink,3));
        for(int i=70;i<=110;i+=10){
            for(int j=-2;j<=2;j++){
                int w=(2-abs(j))*2;
                edge(v.point(i-w,98+j),v.point(i+w,98+j),j?rim:c);
            }
        }
    }
    #include "living_art.inc"
    void workstation(const Life &s){
        if(s.scene(Scene::Sofa)){lounge(s);return;}
        unsigned code=s.studio.pieces[Studio::Desk];
        if(!code)return;
        // The far edge follows the wall more than the front legs do.
        Color c=paintFor(code),trim=accent(s),wood=rgb(0xb36b53),edge=rgb(0xf4b37e);
        surface(89,119,81,89,0,rgb(0x504362));
        for(int x:{90,114})contact(x,x+4,86,88);
        for(int depth:{82,88})for(int x:{90,114}){
            solid(x,x+4,depth-2,depth,0,14,wood,wood,rgb(0x62394a));
            auto p=v.point(x+2,depth);
            rect(p.x-1,p.y-2,3,2,ink);px(p.x,p.y-1,edge);
        }
        solid(89,119,84,87,7,13,rgb(0x834352),wood,rim);
        solid(86,122,79,88,12,16,wood,rgb(0xe49668),rgb(0x814352));
        auto key=v.keyboard();
        auto monitor=v.desk();
        if((code>>4)==6){
            // An unfolded terminal icon becomes a writing desk, with a live prompt.
            solid(92,114,79,82,18,33,metal,rim,deep);
            at(monitor);
            rect(-5,-19,9,5,ink);rect(-7,-16,13,1,c);
            rect(-13,-30,23,13,ink);rect(-12,-29,21,11,c);rect(-11,-28,19,9,deep);
            if(s.usingDesk()){
                // A little ship crosses a scrolling starfield. Each keystroke
                // fires a new pulse, and a hit lights up the frame of the CRT.
                float t=s.arrived;
                int phase=int(12*t)%12, lane=-24+R(2*sinf(3*t));
                for(int i=0;i<6;i++)px(7-(int(t*9)+i*7)%19,-28+(5*i)%9,rim);
                rect(-10,lane-1,2,3,trim);rect(-9,lane,3,1,pearl);
                rect(-11,lane,1,1,rgb(0xff865d));
                int y=-24+R(2*sinf(3*std::floor(t)));
                if(phase<9){
                    rect(2,y-1,3,3,rgb(0xf07883));px(3,y,pearl);
                    rect(-6+phase,y,2,1,pearl);
                }else{
                    int r=phase-8;
                    for(int i:{-1,1}){px(3+i*r,y,pearl);px(3,y+i*r,pearl);}
                    rect(-12,-29,21,1,pearl);
                }
            }else{
                px(-9,-26,pearl);px(-8,-25,pearl);px(-9,-24,pearl);
                rect(-6,-25,5,1,c);rect(-8,-22,10,1,mix(c,metal,3));
                if(int(2*s.clock)%2)rect(3,-23,2,2,pearl);
            }
            at({key.x,key.y+15});
            rect(-10,-15,17,2,metal);
            for(int i=-9;i<6;i+=2)px(i,-15,pearl);
            if(s.home.objects[0].desk){
                int j=int(s.clock*4)%5;px(R(s.home.objects[0].x)-103+j%2,-21-j,pearl);
            }
        }else{
            // The record spins above a low walnut stereo console.
            solid(87,121,79,88,16,20,wood,rim,deep);
            at({key.x,key.y+16});
            oval(-4,-21,11,4,ink);oval(-4,-21,7,3,rim);oval(-4,-21,4,2,c);
            float spin=s.usingDesk()?s.arrived*7:0;
            px(-4+R(8*cosf(spin)),-21+R(3*sinf(spin)),pearl);
            line(12,-24,3,-20,pearl);rect(10,-24,3,4,c);
            at(v.point(104,88));
            rect(-14,-11,28,9,ink);
            for(int i:{-9,8}){oval(i,-7,4,3,wood);oval(i,-7,2,2,deep);px(i,-7,trim);}
            if(s.usingDesk()){
                for(int i=0;i<5;i++)rect(i-3,-6-(i*7+int(s.arrived*8))%4,1,1,trim);
                for(int i=0;i<2;i++){
                    int k=(int(s.arrived*9)+i*7)%14,x=13-i*8-k/4,y=-22-k;
                    rect(x,y-4,1,5,trim);rect(x-2,y,3,2,c);rect(x,y-4,3,1,pearl);
                }
            }
        }
    }
    // The stool slides out from under the desk before the hop.
    void stool(const Life &s){
        if(s.scene(Scene::Sofa))return;
        if(!s.studio.pieces[Studio::Desk])return;
        float u=std::max(s.home.stool,ease(s.seat,0,.55f));
        float x=102-26*u,d=89+3*u;
        contact(x-8,x+8,d-1,d+1);
        auto base=v.point(x,d);
        at(base);
        Color cloth=accent(s);
        rect(-2,-9,5,8,ink);rect(-1,-7,2,5,rim);
        rect(-7,-2,15,2,ink);
        for(int k:{-6,6}){rect(k-1,-2,3,3,ink);px(k,-1,rim);}
        solid(x-9,x+9,d-2,d+2,8,11,mix(cloth,deep,3),cloth,rim);
        auto p=v.point(x,d+2,9);
        rect(p.x-5,p.y,11,1,mix(cloth,pearl,3));
    }
    int cord(const Life &s){
        float t=s.pullTime();
        return 75+R(5*(ease(t,.55f,.82f)-ease(t,.82f,1.05f)));
    }
    void lampLight(const Life &s){
        if(!s.studio.pieces[Studio::Lamp] || !s.lampLevel)return;
        // Blend over the actual side wall, sill, bedding and floor.
        Color warm=mix(rgb(0xffbd76),accent(s),1);
        auto lamp=v.lamp();
        for(int j=-16;j<=31;j++){
            int y=lamp.y+j;
            if(unsigned(y)>=H)continue;
            for(int i=-19;i<=31;i++){
                int x=lamp.x+i;
                if(unsigned(x)>=W)continue;
                int power=std::max(0,4-(i*i+j*j)/70);
                if(j>=6 && abs(i)<8+(j-6)*2/3)
                    power=max(power,4-(j-6)/6);
                int k=R(power*s.lampLevel);
                if(k)f.pixels[y][x]=mix(f.pixels[y][x],warm,k);
            }
        }
    }
    void bedside(const Life &s){
        unsigned code=s.studio.pieces[Studio::Lamp];
        // The bulb sits above the centre of the cabinet lid.
        contact(12,28,90,96);
        solid(12,28,90,96,0,14,metal,rgb(0x8b78a0),deep);
        at(v.point(20,96));
        rect(-4,-13,8,5,rim);rect(1,-13,2,4,deep);
        rect(-5,-7,10,5,rgb(0x9994bf));rect(-4,-6,6,1,metal);
        if(!code)return;
        auto lamp=v.lamp();
        at({lamp.x-16,lamp.y-66});
        int x=16,y=66;
        int dim=R(7*(1-s.lampLevel));
        Color c=mix(paintFor(code),metal,dim),tint=accent(s);
        Color glow=mix(mix(tint,pearl,s.studio.dusk?5:3),rim,dim);
        rect(x-5,y+10,11,4,ink);rect(x-4,y+11,9,2,glow);
        rect(x-2,y,5,11,ink);rect(x-1,y,2,11,rgb(0xd69258));
        if((code>>4)==1){
            for(int j=-5;j<=5;j++){
                int w=6+(j+5)/3;
                rect(x-w,y+j,w*2+1,1,ink);rect(x-w+1,y+j,w*2-1,1,mix(c,glow,4));
            }
            rect(x+(code&8?-4:2),y-3,3,3,mix(pearl,rim,dim));
            for(int i=-7;i<=7;i++){
                int h=std::max(0,6-min(abs(i+3),abs(i-3)+1));
                rect(x+i,y+4-h,1,h,i<1?rim:metal);
            }
            rect(x-9,y+5,19,2,ink);rect(x-8,y+5,17,1,glow);
            rect(x-5,y-6,11,2,ink);px(x,y-7,glow);
        }else{
            oval(x,y,8,8,ink);oval(x,y,7,7,c);oval(x,y,6,6,deep);
            int r=R((2+sinf(3*s.clock))*s.lampLevel);
            rect(x-r,y,r*2+1,1,glow);rect(x,y-r,1,2*r+1,glow);
            px(x-4,y+1,pearl);px(x+3,y-3,c);
            rect(x-4,y-9,9,3,ink);rect(x-3,y-9,7,1,glow);
            rect(x-5,y+6,11,3,ink);rect(x-4,y+7,9,1,glow);
        }
        int yPull=cord(s);
        line(x+6,y+6,x+6,yPull,ink);
        rect(x+5,yPull-1,3,3,ink);rect(x+6,yPull-1,1,2,rgb(0xffbf6c));
    }
    void quilt(const Life &s){
        auto pillow=v.mattress();
        at({pillow.x-46,pillow.y-80});
        unsigned code=s.studio.pieces[Studio::Bed];
        Color cloth=mix(code?paintFor(code):rim,accent(s),4);
        Color shade=mix(cloth,deep,4),light=mix(cloth,pearl,5);
        float t=s.bedTime,pull=ease(t,1.12f,2.18f);
        float billow=4*pull*(1-pull),breath=sinf(s.breath)*ease(t,2,2.6f);
        int left=49-R(18*pull),right=61;
        // Raise the loose corner first. The stitched foot stays pinned to the bed.
        auto edge=[&](int x){
            float u=float(x-left)/(right-left);
            return 78+R(2*u-billow*6*(1-u)+pull*(2-11*u*(1-u))+breath*(1-u));
        };
        int hem=max(85,87+v.point(46,95,10).y-pillow.y-5);
        for(int x=left;x<=right;x++){
            int y=edge(x);
            rect(x,y,1,hem+1-y,ink);
            if(x==left||x==right)continue;
            rect(x,y+1,1,hem-y-1,cloth);
            rect(x,y+1,1,2,light);
            if((right-x)%4==1)px(x,y+2,pearl);
            rect(x,hem-2,1,2,shade);
            if((right-x)%6==2)line(x,hem-3,x-1,hem-1,shade);
        }
        // A four-point embroidered star follows the upper seam.
        int x=(left+right)/2,y=edge(x)+5;
        rect(x-2,y,5,1,pearl);rect(x,y-1,1,3,pearl);px(x,y,shade);
        if(pull>.9f){
            int h=edge(left+6);
            rect(left+5,h-1,4,2,fur);px(left+6,h,rim);px(left+8,h,rim);
        }
        if(pull>0 && pull<1){
            int hand=left+3,top=edge(hand);
            oval(hand,top,3,2,rim);oval(hand,top,2,2,ink);
            px(hand-1,top+1,pearl);px(hand+1,top+1,pearl);
        }
        if(s.nap>.8f && t>=Life::tuckedTime){
            for(int i=0;i<2;i++){
                float u=fmodf(s.arrived*.34f+i*.5f,1.f);
                if(u>.87f)continue;
                int a=57+R(10*u),b=69-R(15*u),w=u<.45f?3:4;
                rect(a,b,w+1,1,pearl);line(a+w,b,a,b+w,pearl);rect(a,b+w,w+1,1,pearl);
            }
        }
    }
    void bed(const Life &s){
        unsigned code=s.studio.pieces[Studio::Bed];
        Color c=code?paintFor(code):accent(s),shade=mix(c,deep,4);
        contact(30,65,85,95);
        if(!code){
            solid(31,64,85,95,0,9,shade,c,metal);
            surface(33,62,86,94,9,metal);
        }else if((code>>4)==4){
            solid(30,65,85,95,0,10,c,shade,rim);
            solid(30,34,85,95,0,20,c,mix(c,pearl,4),shade);
            at(v.point(30,95));
            rect(1,-16,3,1,pearl);rect(5,-7,30,5,pearl);
            rect(6,-4,28,1,rgb(0xc99577));
            rect(25,-7,4,8,rgb(0xda4d5f));px(26,0,ink);
        }else{
            solid(30,65,84,86,9,19,shade,c,rim);
            at(v.point(47,86,19));
            for(int i=0;i<8;i++)line(-15+i*4,3,-13+i*4,0,i%2?pearl:ink);
            at(v.point(30,95));
            for(int i:{2,24}){
                line(i,-8,i+7,0,ink);line(i,0,i+7,-8,ink);
                px(i+4,-4,pearl);
            }
            for(int i:{30,61})solid(i,i+4,86,95,6,13,c,shade,rim);
        }
        solid(34,62,85,95,8,11,shade,mix(c,pearl,5),rim);
        auto p=v.mattress();
        at(p);
        oval(-7,-1,7,4,ink);oval(-7,-1,6,3,pearl);
        rect(-11,1,9,1,rgb(0xeeb794));px(-11,-2,shade);
        if(s.home.keeps.motif){
            rect(-10,-3,7,5,paintFor(s.home.keeps.motif));px(-7,-2,pearl);px(-6,-1,pearl);
        }
        if(s.bedTime<.52f)quilt(s);
    }
    void chest(const Life &s){
        if(s.station()){stationArt(s,s.station());return;}
        unsigned code=s.studio.pieces[Studio::Storage];
        if(!code)return;
        float open=s.rummage();
        Color c=paintFor(code),shadow=mix(c,rim,4),trim=accent(s);
        constexpr int x=View::cabinetX;
        contact(x-10,x+10,86,94);
        if((code>>4)==5){
            solid(x-10,x+10,86,94,0,15,shadow,c,mix(shadow,ink,3));
            at(v.chest());
            rect(-10,-15,20,15,ink);rect(-9,-14,18,12,shadow);
            rect(-8,-10,16,7,c);rect(-2,-11,4,10,trim);
            int lid=-17-R(10*open);
            if(open>0){
                rect(-9,-15,18,5,ink);rect(-8,-14,16,3,deep);
                for(int i:{-6,-2,3})rect(i,-12-R(open*(5+i%3)),4,5,i<0?pearl:trim);
            }
            solid(x-11,x+11,85,94,-lid-6,-lid,mix(c,rim,3),mix(c,pearl,3),shadow);
            surface(x-10,x+10,88,90,-lid,trim);
            surface(x-2,x+2,86,94,-lid,trim);
            edge(v.point(x-1,86,-lid),v.point(x-1,93,-lid),pearl);
            at(v.chest());
            rect(-11,lid,22,7,ink);rect(-10,lid+1,20,5,c);
            rect(-9,lid+1,18,1,pearl);rect(-2,lid+1,4,5,trim);
            rect(-4,lid+6,8,3,ink);rect(-3,lid+7,6,1,pearl);
            for(int i:{-5,2}){rect(i,lid+2,4,3,trim);px(i+1,lid+3,pearl);}
        }else{
            solid(x-9,x+9,86,94,0,23,shadow,c,mix(c,deep,6));
            at(v.chest());
            rect(-9,-23,18,23,ink);rect(-8,-22,16,20,shadow);
            rect(-9,-25,8,4,ink);rect(-8,-24,6,3,c);
            for(int i:{0,2}){
                int y=-21+i*6;
                rect(-7,y,14,5,c);rect(-3,y+1,6,3,metal);rect(-2,y+2,4,1,pearl);
            }
            if(open>0){
                float front=94+open*6;
                solid(x-7,x+7,94,front,11,15,c,pearl,shadow);
                for(int k=-4;k<=4;k+=4)surface(x+k,x+k+1,94,front,15,k?trim:rim);
            }
            at(v.drawer(open));
            rect(-7,-2,14,5,c);rect(-3,-1,6,3,metal);rect(-2,0,4,1,pearl);
            at(v.chest());
            rect(-8,-2,16,1,trim);
        }
    }
    #include "home_art.inc"
    void room(const Life &s,float shock){
        float t=s.clock;
        // The rear wall projects into a smaller rectangle. Connect its four
        // edges to the stationary lip, back to front, with no exposed holes.
        constexpr Color wall[]={rgb(0x303663),rgb(0x414775),rgb(0x505789),
            rgb(0x5d669d),rgb(0x7177a8),rgb(0x8988ad),rgb(0xa298b1)};
        const int left=21+v.back.x,right=138+v.back.x,top=15+v.back.y,bottom=72+v.back.y;
        rect(0,0,W,H,deep);
        Color light=s.studio.hue?mix(accent(s),pearl,s.studio.dusk?2:5):rgb(0xd2effa);
        const auto &sky=s.home.time;
        int night=sky.known?R((1-sky.sun())*3):0;
        int dusk=sky.sky()>=LocalTime::Overcast||(sky.live()&&sky.dark())?0:R(sky.amber()*3);
        auto ambient=[&](Color c){
            return mix(mix(c,rgb(0x101c44),night),rgb(0xeb825a),dusk);
        };
        light=ambient(light);
        // Ceiling ribs, two recessed luminaires, then the return walls.
        for(int y=3;y<top;y++){
            int k=(y-3)*100/(top-3);
            rect(3,y,154,1,k<10?ink:k<22?metal:k<72?rgb(0x283458):k<80?metal:rgb(0x10152e));
            for(int x:{16,48,80,112,144}){
                int p=x+((80-x)/4+v.back.x)*k/100;
                px(p,y,deep);px(p+1,y,wall[1]);
                if((x==48||x==112)&&k>26&&k<68){
                    int radius=6-k/20;
                    rect(p-radius-3,y,2*radius+7,1,rgb(0x384974));
                    rect(p-radius,y,2*radius+1,1,rgb(0x698ab0));
                    rect(p-radius+1,y,2*radius-1,1,k<38?mix(light,metal,3):light);
                }
            }
        }
        // Every horizontal cut through the floor joins corresponding points
        // on the front and rear edges. A tapering pool of window light crosses it.
        for(int y=bottom;y<=108;y++){
            int u=(y-bottom)*100/(108-bottom);
            Color ground=u<4?rgb(0x13172e):u<9?rgb(0x393552):u<20?rgb(0x534d71):
                         u<42?rgb(0x6b6287):u<72?rgb(0x796e93):u<90?rgb(0x665c80):rgb(0x504865);
            rect(0,y,W,1,ambient(ground));
            int l=v.point(23,72+.36f*u).x+u/2;
            if(u>4){
                int width=26+u/4;
                rect(l-3,y,width+6,1,ambient(u<18?rgb(0x51618a):rgb(0x797da6)));
                rect(l,y,width,1,ambient(u<18?rgb(0x768ebb):u<63?rgb(0x9caed3):rgb(0x8e94ba)));
            }
            if(u<4||(u>=17&&u<20)||(u>=39&&u<42)||(u>=69&&u<72))
                rect(0,y,W,1,u<4?rgb(0x101427):rgb(0x413b61));
        }
        for(int i=-4;i<=4;i++){
            float x=80+i*17;
            edge(v.point(x,72),v.point(x,108),rgb(0x49446a));
        }
        for(int i=0;i<2;i++){
            // Moonlit left return, warmer reflected light from the crack on the right.
            constexpr Color sides[2][6]={
                {rgb(0x192139),rgb(0x2a405d),rgb(0x395979),rgb(0x4c7190),rgb(0x668da4),rgb(0x88b3c4)},
                {rgb(0x241e39),rgb(0x443552),rgb(0x614864),rgb(0x805d77),rgb(0x9f7280),rgb(0xd19a95)}};
            const auto &panel=sides[i];
            int w=i?156-right:left-3;
            for(int j=0;j<w;j++){
                int x=i?156-j:3+j,k=j*100/w;
                int y=3+(top-3)*j/w,b=108+(bottom-108)*j/w;
                Color c=panel[k<8?0:k<14?1:k<20?3:k<43?2:k<49?0:k<54?4:k<80?3:k<90?2:k<96?1:0];
                rect(x,y,1,b-y,ambient(c));
                rect(x,y,1,3,deep);px(x,y+3,panel[4]);
                rect(x,b-4,1,5,deep);px(x,b-4,panel[5]);
                for(int h:{25,70}){
                    int p=y+(b-y)*h/100;
                    px(x,p,deep);px(x,p+1,panel[4]);
                }
                int p=y+(b-y)*38/100;
                if(k>23&&k<42){
                    rect(x,p,1,(b-y)/5,deep);
                    for(int n=0;n<3;n++)px(x,p+3+n*4,panel[3]);
                }
                if(k>57&&k<76){
                    rect(x,p,1,6,deep);
                    if(k>60&&k<73)rect(x,p+1,1,3,i?rgb(0xffbf94):rgb(0xa4e9ef));
                }
            }
        }
        at(v.back);
        // Keep the back plane in shadow. Light from the window falls off in
        // pixel bands, with contact shadows at the ceiling, corners and skirting.
        Color rear[]={rgb(0x0d1126),rgb(0x151b37),rgb(0x1c2547),rgb(0x25305a),
                                rgb(0x303e6b),rgb(0x374f79),rgb(0x43648e),rgb(0x577eaa)};
        if(s.home.play.saved.theme){
            Color dyes[]={deep,rgb(0x3f8886),rgb(0x944f64),rgb(0x6e5597)};
            for(int i=2;i<8;i++)rear[i]=mix(rear[i],dyes[s.home.play.saved.theme],3);
        }
        for(auto &c:rear)c=mix(mix(c,deep,night),rgb(0xbc605f),dusk/2);
        for(int y=15;y<72;y++){
            int shade=y<17?0:y<20?1:y<25?2:y<35?3:y<62?4:y<67?3:y<70?2:0;
            rect(21,y,118,1,rear[shade]);
            if(y>=21&&y<70){
                int end=65+(y-21)/3;
                rect(23,y,end-23,1,rear[min(5,shade+1)]);
                if(y>54){
                    int x=25+(y-54)/2;
                    rect(x,y,34,1,rear[y<65?7:6]);
                }
            }
            for(int i=0;i<3;i++){
                int band=i*3;
                rect(21+band,y,3,1,rear[min(shade,i+1)]);
                rect(136-band,y,3,1,rear[min(shade,i+1)]);
            }
        }
        for(int x:{21,66,137}){
            rect(x,15,1,57,rear[0]);rect(x+1,19,1,50,rear[5]);
            for(int y:{18,67}){rect(x+2,y,2,2,rear[0]);px(x+2,y,rear[6]);}
        }
        rect(22,70,116,1,rgb(0x48577d));
        // The deeper sky is clipped to the window, independent of the shelf.
        at(v.window());
        rect(10,22,42,40,rear[0]);rect(11,23,40,37,rgb(0x526797));
        rect(12,59,38,1,rgb(0x9fbfdd));rect(12,24,1,34,rgb(0x728cb3));
        rect(13,25,36,33,metal);rect(14,26,34,31,rgb(0x374979));
        int dx=v.sky.x-v.back.x,dy=v.sky.y-v.back.y;
        Color horizon=s.studio.hue?mix(rgb(0x849ec4),accent(s),s.studio.dusk?2:4):rgb(0x849ec4);
        rect(14,42+dy,34,15-dy,mix(horizon,metal,3));rect(14,48+dy,34,9-dy,horizon);
        for(int i=0;i<12;i++)px(16+((i*13+31+dx)%31),28+(i*7+14+dy)%14,wall[6]);
        for(int j=-6;j<=6;j++)for(int i=-6;i<=6;i++){
            int r=i*i+j*j,x=25+i+dx,y=36+j+dy;
            if(x>=14&&y>=26&&r<=40)px(x,y,r>27?rgb(0xe7c9be):rgb(0xffead3));
        }
        for(int i=-2;i<14;i++){
            int h=45+((i*i+3*i+20)%9)+dy/2,x=14+3*i+dx/2;
            int a=max(x,14),b=min(x+3,48);
            if(a>=b)continue;
            rect(a,h,b-a,57-h,deep);
            if(x+1>=14&&x+1<48){
                px(x+1,h+2,(i+int(t))%6?wall[4]:pearl);
                if(i%3==0)rect(x+1,h-3,1,3,metal);
            }
        }
        for(int x:{11,50})for(int y:{23,59})px(x,y,wall[5]);
        daylight(s);decor(s);windowLife(s);
        for(int i=0;i<16;i++){
            at(i%2?v.rack:v.near);
            int x=15+((i*37)%120)+R(2*sinf(t*tau/5+i));
            int y=88-((i*23+int(4*t))%60);
            px(x,y,i%3==0?rgb(0xffdca8):wall[5]);
        }
        at(v.pet);
        // The seam brightens as the creature inspects it or startles.
        for(int y=14;y<96;y++){
            int x=146-(y/15)%3+(y<54?2:0)+(y>85?(85-y)/3:0);
            int a=(y>60)+(y>84)+R(shock*2);
            rect(x-a-1,y,3+2*a,1,y<31?wall[4]:wall[6]);
            rect(x-a/2,y,1+a,1,y<32?wall[5]:rgb(0xffc8af));
            if(y>55)px(x,y,pearl);
        }
        for(int i=0;i<4;i++){
            int x=140-i*3,y=93-(int(4*t)+i*17)%60;
            rect(x,y,1+(i==1),1+(i==1),pearl);
        }
        auto crack=v.point(144,96);
        at(crack);
        rect(-9,0,18,1,rgb(0xffc8af));rect(-2,1,14,1,wall[6]);
        rug(s);
        float foot=FloorView::depth(s.z);
        if(foot>=88)workstation(s);
        if(foot>=89)stool(s);
        if(foot>=94)chest(s);
        if(foot>=95)bed(s);
        if(s.usingDesk() && s.studio.pieces[Studio::Desk]>>4==6)
            aura(v.point(103,82,22),19,accent(s),3);
        lampLight(s);
        bedside(s);
    }
    void foreground(){
        // Wires and the service grille occlude the room, inside a fixed bevel.
        at(v.near);
        for(int i=0;i<3;i++){
            int end=57+i*9;
            for(int x=-2;x<end;x++){
                int y=R((19-i*5)*sinf(tau*(end-x)/(end*2)))+1;
                rect(x,y,1,i==1?1:2,deep);
            }
        }
        rect(-2,108,W+4,14,deep);
        rect(-2,107,W+4,1,rgb(0xa8a2bc));
        for(int x=26;x<W;x+=26){
            rect(x+2,109,23,7,metal);rect(x+4,110,19,5,ink);
            rect(x+5,110,16,1,rgb(0x414775));
        }
        for(int i=0;i<3;i++){
            int x=135+9*i,y=103-i*5;
            rect(x,y,11,12,ink);rect(x+1,y+1,9,9,metal);
            rect(x+1,y+1,9,1,rim);rect(x+3,y+4,3,1,i==1?pearl:rim);
        }
        at({});
        for(int i=0;i<4;i++){
            Color hi=i==0?ink:i==1?rgb(0x9694b5):i==2?rim:deep;
            Color lo=i==0?ink:i==1?rim:i==2?metal:deep;
            rect(i,i,W-2*i,1,hi);rect(i,i,1,H-2*i,hi);
            rect(i,H-i-1,W-2*i,1,lo);rect(W-i-1,i,1,H-2*i,lo);
        }
        for(int x:{4,153})for(int y:{4,113}){
            rect(x,y,3,3,ink);px(x+1,y+1,rim);px(x+1,y,rgb(0x8988ad));
        }
    }
    // The antenna is sampled from a curling arc. Its detached tip lags behind.
    void antenna(int x,int y,int face,float t,float sleep,float alarm,float lean){
        int ox=x,oy=y;
        float sw=2.5f*sinf(t*tau/3)+4*lean;
        for(int i=0;i<=42;i++){
            float u=i/42.f,theta=(.37f+.68f*u)*tau;
            float rx=10-3*sleep+alarm,ry=12-4*sleep+2*alarm;
            int ax=x+face*R((cosf(theta)+.685f)*rx+sw*u);
            int ay=y+R((sinf(theta)-.73f)*ry+u*(1.4f*sinf(t*tau/2.5f)-6));
            line(ox,oy,ax,ay,ink);
            if(i<7)line(ox-face,oy,ax-face,ay,fur);
            ox=ax;oy=ay;
        }
        int sx=ox-face*(4+R(sinf(t*tau/3))),sy=oy+3+R(sinf(t*tau/1.5f));
        // The pilot light stays legible even at the far wall.
        int prior=zoom;
        if(zoom<256){sx=scaled(sx);sy=scaled(sy);zoom=256;}
        rect(sx-2,sy-2,5,5,rgb(0xa66178));
        rect(sx-1,sy-1,3,3,sleep>.8f?rgb(0xc33542):rgb(0xff3827));
        px(sx-1,sy-1,rgb(0xff8760));
        zoom=prior;
    }
    void reach(int cx,int cy,int x,int y,float u,Color trim){
        if(u<=0)return;
        int dir=x<cx?-1:1;
        int shoulder=cx+dir*8,ax=R(shoulder+(x-shoulder)*u),ay=R(cy+7+(y-cy-7)*u);
        int elbow=(shoulder+ax)/2,mid=(cy+6+ay)/2+2;
        for(int i=-1;i<=1;i++){
            line(shoulder,cy+5+i,elbow,mid+i,ink);
            line(elbow,mid+i,ax,ay+i,i==-1?rim:ink);
        }
        oval(ax,ay,3,2,rim);oval(ax,ay,2,2,ink);
        px(ax-1,ay-1,trim);px(ax+1,ay-1,trim);
    }
    void hands(const Life &s,int cx,int cy){
        float t=s.pullTime();
        if(t>0 && t<1.4f){
            float u=ease(t,.08f,.52f)-ease(t,1.02f,1.38f);
            auto lamp=v.lamp();
            reach(cx,cy,lamp.x+6-origin.x,lamp.y+cord(s)-66-origin.y,u,pearl);
        }
        if(s.seat>0){
            auto d=v.keyboard();
            int x=d.x-origin.x,y=d.y-origin.y+16;
            float u=ease(s.seat,.72f,1.f);
            if(s.studio.pieces[Studio::Desk]>>4==6){
                float tap=sinf(tau*s.arrived*3);
                reach(cx,cy,x-1,y-16+R(tap),u,accent(s));
                reach(cx-1,cy+2,x-8,y-16-R(tap),u,pearl);
                if(s.usingDesk()){
                    Color light=mix(rim,accent(s),int(s.arrived*12)%12>=9?6:4);
                    rect(cx+12,cy-4,1,8,light);rect(cx+11,cy-6,1,2,light);
                }
            }else{
                float scratch=ease(s.arrived,.8f,1.6f)-ease(s.arrived,2.3f,3.2f);
                reach(cx,cy,x-11+R(2*sinf(s.arrived*8)),y-12-R(9*scratch),u,pearl);
            }
        }
        if(s.act==Act::Storage && s.arrived>0){
            auto d=v.chest();
            float open=s.rummage();
            bool lid=s.studio.pieces[Studio::Storage]>>4==5;
            auto grip=lid?v.point(View::cabinetX-7,94,14+10*open):v.drawer(open);
            int x=grip.x-origin.x,y=grip.y-origin.y;
            reach(cx,cy,x,y,ease(open,0,.32f),pearl);
            if(open>.8f){
                int a=d.x-v.walk().x+3,b=d.y-v.walk().y-23-R(4*sinf(s.arrived*4));
                rect(a-2,b,5,1,pearl);rect(a,b-2,1,5,pearl);
            }
        }
    }
    void creature(const Life &s) {
        const float t=s.clock, alarm=s.alarm, nap=s.nap, lean=s.lean;
        const float walk=min(1.f,(fabsf(s.speed)+fabsf(s.zSpeed)*27)/19),stride=s.stride;
        const float breath=sinf(s.breath),turn=1-fabsf(s.gaze);
        const int face=s.gaze<0?-1:1;
        const int lift=R(14*s.jump);
        const unsigned kind=s.playing()?s.object()>>4:0;
        float beat=s.playTime()*tau*1.6f;
        int cx=R(s.x+face*(3*lean-3*alarm)+s.bliss*2*breath+(kind==7?2*sinf(beat*.5f):0));
        int cy=R(80+breath+10*nap+5*s.bliss-16*alarm-2*walk*fabsf(sinf(stride))
            -(kind==7?2.5f*(1+cosf(beat)):0)-(kind==6?fabsf(sinf(beat)):0))-lift;
        int rx=R(14+4*nap-3*alarm-2*turn+3*s.bliss);
        int ry=R(12-7*nap+alarm-3*s.bliss);
        int feet=95-lift;
        float rise=0;
        float sit=ease(s.seat,.2f,.94f);
        bool vinyl=s.usingDesk() && s.studio.pieces[Studio::Desk]>>4==7;
        if(s.seat>0){
            auto d=v.seat(1);
            float arc=4*sit*(1-sit);
            cx+=R(sit*(d.x-origin.x-s.x));
            cy+=R(sit*(d.y-origin.y-90)-8*arc+(vinyl?2*sinf(9*s.arrived):0));
            rx-=R(2*sit);ry-=R(2*sit);
            feet+=R(sit*(d.y-origin.y-95)-9*arc);
            rise=sit;
        }
        if(s.bedTime>0){
            float b=s.bedTime;
            float hop=std::clamp((b-.22f)/.56f,0.f,1.f);
            float arc=4*hop*(1-hop);
            if(s.act!=Act::Nest&&s.act!=Act::Sleep)arc*=1-.35f*ease(s.age,0,.3f);
            float crouch=ease(b,0,.22f)-ease(b,.22f,.36f);
            float land=ease(b,.67f,.8f)-ease(b,.8f,1.02f);
            float scoot=ease(b,.88f,1.68f),curl=ease(b,1.55f,2.48f);
            rise=ease(hop,0,1);
            float squash=3*crouch+3*land;
            auto pillow=v.mattress();
            int dx=pillow.x-origin.x-46,dy=pillow.y-origin.y-80;
            cx+=R((dx-3)*rise-10*scoot);
            cy+=R((dy-13)*rise-12*arc+squash+6*curl-10*nap+1.5f*sinf(tau*scoot));
            rx+=R(squash-2*rise-4*nap);
            ry+=R(-squash-4*curl+7*nap);
            feet=95-R((13-dy)*rise+16*arc);
        }
        if(s.home.flight>0){
            int ceiling=R((13+v.back.y/2-origin.y)*256.f/zoom);
            cy+=R((ceiling+14-cy)*s.home.flight);
            feet=cy+12-R(26*s.home.flight);rise=s.home.flight;
        }else if(!s.seat&&!s.bedTime){
            cx+=R(6*s.home.gesture.lean);
            if(s.scene(Scene::Glass)){
                float press=s.home.glass*(1-ease(s.arrived,1.35f,1.9f));
                rx+=R(3*press);ry-=R(2*press);
            }
            if(s.scene(Scene::Push)&&s.arrived>0)cy+=R(2*sinf(10*s.arrived));
            if(s.scene(Scene::Brace))cy+=R(2*sinf(23*s.age));
            if(s.scene(Scene::Wait))cy+=4;
            if(s.scene(Scene::Welcome))cy-=R(5*fabsf(sinf(7*s.arrived)));
        }
        if(s.scene(Scene::Sofa)&&s.arrived>0){cy-=10;feet-=9;rise=1;}
        if(s.scene(Scene::Reunion))cy-=R(8*fabsf(sinf(10*s.arrived)));
        if(s.act==Act::Hunt){
            int gx=R(s.target+5*sinf(4*s.age));
            int gy=R(52+4*sinf(5*s.age)-8*s.jump);
            rect(gx-2,gy,5,1,rgb(0xffbc7a));rect(gx,gy-2,1,5,pearl);
            px(gx-3,gy+2,pearl);px(gx+3,gy-3,rgb(0xffdab1));
        }
        if(rise<.95f){
            int shadow=R((rx+2)*(1-rise));
            oval(cx,96,shadow,2,rgb(0x423958));oval(cx,96,max(1,shadow-4),1,metal);
        }
        if(sit>.5f){
            for(int i:{4,9}){
                int foot=cy+17+R(1.5f*sinf(s.arrived*7+i));
                line(cx+i-2,cy+6,cx+i,foot,ink);
                rect(cx+i,foot,4,2,ink);px(cx+i+3,foot,rim);
            }
        }else for(int i=0;i<4;i++){
            float step=stride+(i==1||i==3?tau*.5f:0);
            int hip=cx+face*(i*5-8),toe=hip+face*R(3*cosf(step)*walk+(i-1)*alarm);
            int foot=feet-R(4*max(0.f,sinf(step))*walk+(i==3?lean*5:0));
            int knee=(toe+hip)/2-face*2;
            int mid=(cy+ry-2+foot)/2;
            line(hip,cy+4,knee,mid,ink);line(knee,mid,toe,foot,ink);
            line(toe,foot,toe+face,foot,ink);
        }
        if(s.home.flight>.65f){
            line(cx,cy+6,cx+7,cy+19,ink);rect(cx+5,cy+18,5,4,rgb(0xff3827));
        }else antenna(cx-face*4,cy-ry+3,face,t,nap,s.lag+(s.scene(Scene::Brace)?sinf(t*32):0),lean);
        // Each swept tuft has an independent angle and length. No stored frames.
        for(int i=0;i<18;i++){
            float a=(.19f+.59f*i/17)*tau;
            float drift=sinf(i*3.45f+t*tau/1.5f);
            float len=(1-nap)*((i*7%5)+2+drift+4*walk+5*alarm+2*s.fear);
            int x=cx+face*R((rx-2)*cosf(a)),y=cy+R((ry-2)*sinf(a));
            int end=x-face*R(len*(.85f-.3f*cosf(a)));
            int tip=min(cy+ry+1,y+R(len*(.8f*sinf(a)+.3f*drift+.42f)));
            for(int k=-2;k<=2;k++)line(x,y+k,end,tip,i%3==0?rim:fur);
        }
        oval(cx,cy,rx,ry,fur);
        oval(cx+face,cy+1,rx-1,ry-1,ink);
        for(int i=0;i<6;i++) {
            int x=cx-face*(rx-2+i%3),y=cy+(i-3)*ry/4;
            line(x+5*face,y-2,x,y,i%2?fur:rim);
            int d=(int(t*10)+i*7)%15;
            if(nap<.6f && i%2==0)px(x-face*(6+d),y+d/3,ink);
        }
        if(s.bliss>.45f){
            for(int i=0;i<3;i++){
                float u=fmodf(t*1.3f+i*.33f,1.f);
                int ax=cx+face*(16+i*3),ay=cy-R(14*u);
                px(ax,ay,pearl);
                if(u<.55f){rect(ax-1,ay,3,1,pearl);rect(ax,ay-1,1,3,pearl);}
            }
        }
        // The tufts on its back face the viewer during a walk away.
        outfit(s,cx,cy,ry);
        if((s.scene(Scene::Sulk)&&s.arrived>0&&s.arrived<5)||
          (s.zSpeed>.42f && std::abs(s.speed)<17 && s.alarm<.1f && !s.object())){
            for(int i=-1;i<=1;i++){
                line(cx+i*5-2,cy-2,cx+i*5,cy+1,fur);
                line(cx+i*5,cy+1,cx+i*5+2,cy-2,fur);
            }
            return;
        }
        // Tint the cheek facing the light before painting the eyes.
        bool display=sit>.15f && s.usingDesk() && s.studio.pieces[Studio::Desk]>>4==6;
        int power=display?R(sit*(3.2f+.6f*sinf(7*t))):
            R(s.lampLevel*std::clamp((58-cx)*.135f,0.f,3.f));
        if(power && !s.home.flight && !s.home.glass){
            int side=display?1:-1;
            Color light=display?rgb(0x76dfff):rgb(0xffb572);
            for(int j=-ry;j<=ry;j++)for(int i=2;i<rx;i++){
                if(i*i*ry*ry+j*j*rx*rx>=rx*rx*ry*ry)continue;
                int weight=power*(i+3)/rx;
                if(weight)rect(cx+side*i,cy+j,1,1,mix(ink,light,weight));
            }
        }
        int tilt=R(lean*2+breath*.55f);
        for(int i:{-1,1}){
            int x=cx+face*R((5+lean*2)*(1-turn)+i*4);
            int y=cy+1-i*tilt-R(3*s.jump+2*lean);
            y-=R(3*sit);
            if(kind==4){x+=R(2*sinf(5*s.playTime()))-2;y+=2;}
            if(kind==6)y+=R(2*sinf(4*s.playTime()));
            if(s.object() && s.arrived>0 && !kind)y-=3;
            if(s.bliss>.52f || (vinyl && s.arrived>2.5f)){
                rect(x-2,y,4,1,pearl);px(x-3,y+1,pearl);px(x+2,y+1,pearl);
            }else if(nap>.7f || s.blink>0){
                rect(x-2,y,4,1,pearl);px(x+2,y-1,pearl);
            }else{
                int h=max(1,R(4+i+alarm*2+lean-2*nap-2*(1-s.energy)));
                rect(x-1,y-h/2,2,h,pearl);
                px(x-1,y-h/2-1,pearl);px(x,y-h/2+h,pearl);
            }
        }
        hands(s,cx,cy);
        chores(s,cx,cy);
        pastime27(s,cx,cy);
        if(s.object() && s.arrived>0)pastime(s,cx,cy);
    }
};
void Art::pastime(const Life &s,int cx,int cy){
    unsigned code=s.object(), kind=code>>4;
    const float t=s.playTime();
    Color c=paintFor(code), honey=rgb(0xffbc67), mint=rgb(0x78ffdb), wood=rgb(0xb86254);
    const int x=kind==4?87:102;
    auto star=[&](int a,int b,Color k){
        rect(a-2,b,5,1,k);rect(a,b-2,1,5,k);px(a,b,pearl);
    };
    auto paw=[&](int a,int b){
        line(cx+8,cy+6,a,b,ink);line(cx+8,cy+7,a,b+1,ink);
        oval(a,b,2,2,ink);px(a,b-1,rim);
    };
    if(!s.playing()){
        // The slot stays reserved throughout. Reversing the arc puts the same object back.
        float u=std::clamp(min(s.arrived,.85f+s.playLeft())/.85f,0.f,1.f);
        u=u*u*(3-2*u);
        int a=75+s.rack(s.slot)*17;
        int i=R(a+(x-a)*u+8*sinf(u*tau*.5f)+(1-u)*(v.rack.x-v.walk().x));
        int j=R(25+62*u+(1-u)*(v.rack.y-v.walk().y));
        for(int k=1;k<=3;k++)px(i+k*2,j-2*k,k==1?pearl:c);
        item(i,j,code,true);
        return;
    }
    oval(x,96,16,2,metal);
    switch(kind){
    case 4: { // A spread of cream paper with a folded corner and a turning leaf.
        int y=89+R(sinf(t*3)), flip=int(t/2.1f);
        for(int i=-13;i<=13;i++){
            int top=y-abs(i)/4;
            rect(x+i,top-1,1,12,ink);
            if(abs(i)<13)rect(x+i,top,1,10,c);
            if(abs(i)<12)rect(x+i,top,1,8,i<0?rgb(0xffd395):pearl);
            if(i && abs(i)<10 && abs(i)>1){
                for(int k=0;k<3;k++)
                    if(abs(i)<7+(k+flip)%4)px(x+i,top+2+k*2,rgb(0xa66b59));
            }
        }
        rect(x,y,1,10,wood);rect(x+8,y+4,2,6,rgb(0xe04349));
        float phase=fmodf(t,2.1f);
        if(phase>1.5f){
            float angle=(phase-1.5f)*tau/1.2f;
            int end=R(11*cosf(angle)),rise=R(6*sinf(angle));
            for(int i=0;i<=abs(end);i++){
                int h=i*(rise+2)/max(1,abs(end));
                rect(x+(end<0?-i:i),y-h,1,8,rgb(0xfff9dc));
            }
            line(x+end,y-rise-2,x+end,y+5-rise,honey);
        }
        oval(x-11,y+4,2,2,ink);oval(x+11,y+4,2,2,ink);
        break;
    }
    case 7: { // Turntable, tone arm, headphones and drifting eighth notes.
        float angle=t*tau*1.6f;
        rect(x-14,88,29,8,ink);rect(x-13,89,27,5,wood);rect(x-12,93,25,1,honey);
        oval(x-2,87,12,6,ink);oval(x-2,87,9,4,rim);oval(x-2,87,8,3,ink);
        oval(x-2,87,4,2,c);px(x-2,87,pearl);
        for(float offset:{0.f,3.14f})rect(x-3+R(7*cosf(angle+offset)),87+R(3*sinf(angle+offset)),2,1,pearl);
        line(x+11,83,x+6,88,pearl);rect(x+10,81,3,4,honey);rect(x+4,87,3,2,metal);
        px(x-11,92,mint);
        for(int i=-1;i<=1;i+=2){
            line(cx+i*13,cy,cx+i*11,cy-10,ink);
            line(cx+i*11,cy-10,cx+i*6,cy-13,ink);
            rect(cx+i*13-3,cy-3,6,10,ink);rect(cx+i*13-2,cy-2,4,7,c);
            rect(cx+i*13-1,cy,2,3,metal);
        }
        rect(cx-6,cy-13,13,2,ink);rect(cx-6,cy-13,13,1,c);
        for(int i=0;i<3;i++){
            float u=fmodf(t/1.875f+i/3.f,1.f);
            int a=x+R(4*sinf(u*tau+i)+18*u),b=77-R(29*u);
            Color k=i==0?pearl:i==1?mint:honey;
            oval(a,b,2,1,k);rect(a+1,b-6,1,7,k);rect(a+2,b-6,2,2,k);
        }
        break;
    }
    case 6: { // The borrowed controller plays a rhythm game in midair.
        int beat=R(1.5f*sinf(12*t)),y=85+abs(beat);
        for(int d:{-1,1}){
            line(cx+8,cy+6,x+d*11,y+4+d*beat,ink);
            line(cx+8,cy+7,x+d*11,y+5+d*beat,ink);
        }
        rect(x-12,y-5,25,11,ink);rect(x-10,y-6,21,2,ink);
        for(int d:{-1,1}){
            int a=x+d*10;
            oval(a,y+2,5,7,ink);oval(a,y+2,4,6,c);
            rect(a-2,y+6,5,2,rim);
        }
        rect(x-11,y-4,23,8,c);rect(x-9,y-5,19,1,pearl);
        rect(x-2,y,5,2,metal);px(x,y,mint);
        rect(x-11,y,7,2,ink);rect(x-9,y-2,2,6,ink);
        oval(x+6,y+1,2,2,beat<0?pearl:rgb(0xd83858));
        oval(x+10,y-2,2,2,beat>0?pearl:honey);
        for(int d:{-1,1}){
            float u=fmodf(t*1.91f+(d<0?.5f:0.f),1.f);
            int a=x+d*(7+R(4*u)),b=77-R(15*u);
            star(a,b,d<0?mint:honey);
            int grip=y+4+d*beat;
            oval(x+d*11,grip,2,2,ink);px(x+d*11,grip-1,rim);
        }
        break;
    }
    case 1: { // The moon rises out of the little photograph.
        int y=83+R(2*sinf(t*2));
        rect(x-13,y-10,26,21,ink);rect(x-12,y-9,24,19,pearl);rect(x-10,y-7,20,14,c);
        int moon=y-5-R(8*(1-cosf(t*1.55f)));
        oval(x+3,moon,4,4,honey);oval(x+3,moon,3,3,pearl);
        for(int i=-10;i<10;i++){
            int h=max(1,9-min(abs(i+5),abs(i-6)+3));
            rect(x+i,y+7-h,1,h,i<1?rim:metal);
        }
        star(x-6,moon-6,pearl);paw(x-12,y+4);
        break;
    }
    case 2: {
        int lift=R(9*max(0.f,sinf(4*t)));
        rect(x-11,80,24,16,ink);rect(x-10,84,22,10,c);
        for(int i=0;i<22;i++){
            int j=i*lift/21;
            rect(x-11+i,77-j,1,4,ink);
            if(i%6<3){rect(x-11+i,78-j,1,2,pearl);rect(x-10+i,81,1,2,pearl);}
        }
        for(int i=0;i<4;i++)rect(x-1+i,86+i,1,7-2*i,ink);
        if(!lift)star(x+14,74,honey);
        paw(x-10,83);break;
    }
    case 3: {
        rect(x-11,78,13,16,ink);rect(x-10,79,11,14,c);
        for(int i=0;i<3;i++){
            int y=76-R(12*max(0.f,sinf(3*t-2*i)));
            rect(x-9+i*5,y,10,19,ink);rect(x-8+i*5,y+1,8,17,pearl);
            for(int k=0;k<3;k++)rect(x-7+i*5,y+3+k*3,6,1,wood);
        }
        rect(x-12,82,25,14,ink);rect(x-11,83,23,11,c);
        rect(x-5,86,11,5,pearl);rect(x-3,88,7,1,rim);
        paw(x-10,81+R(3*sinf(3*t)));break;
    }
    case 5: {
        float u=max(0.f,sinf(2.5f*t));
        int y=80-R(15*u);
        rect(x-10,83,22,13,ink);rect(x-9,84,20,10,c);rect(x-1,84,4,10,honey);
        if(u>.3f){
            oval(x,y+8,5,4,ink);px(x-2,y+8,pearl);px(x+2,y+8,pearl);
            star(x+14,y+2,pearl);
        }
        rect(x-12,y-1,26,6,ink);rect(x-11,y,24,4,c);rect(x-1,y,4,4,honey);
        rect(x-4,y-4,4,4,pearl);rect(x+2,y-4,4,4,pearl);paw(x-11,y+3);break;
    }
    default: {
        item(x,88,code,false);
        for(int i=0;i<5;i++){
            float u=fmodf(t*.39f+i*.2f,1.f);
            int a=x+R(18*u*sinf(u*tau+i)),b=83-R(u*34);
            star(a,b,i%2?c:honey);
        }
        paw(x-6,84+R(4*sinf(4*t)));break;
    }
    }
}
}
void render(Frame &f,const Life &s,float opening,bool away,View view){
    Art a{f,view};
    a.room(s,max(s.alarm,s.act==Act::Inspect?s.lean*.65f:0.f));
    a.at(view.rack);a.shelf(s);
    a.loose(s);
    a.signals(s);
    if(!away){
        a.visitorPlane(s);
        a.creature(s);a.cargo(s);
        a.closeUp(s);
        if(s.bedTime>=.52f){
            a.quilt(s);
            if(s.home.play.cover>0){
                a.at(view.mattress());a.rect(-10,-7,22,7,rgb(0x766bac));
                for(int i:{-5,4})a.rect(i,-6,3,2,pearl);
            }
        }
        if(s.remembered>0){
            int x=R(s.x)+(s.x>90?-21:21),y=R(50+16*s.remembered);
            Color glow=s.act==Act::Startle||s.act==Act::Flee?rgb(0xa0dcff):rgb(0xffb56b);
            int r=s.remembered>.3f?3:1;
            a.rect(x-r,y,2*r+1,1,glow);a.rect(x,y-r,1,2*r+1,glow);
            a.px(x,y,pearl);a.px(x-4,y+4,pearl);a.px(x+4,y-3,pearl);
        }
    }
    if(FloorView::depth(s.z)<88)a.workstation(s);
    if(FloorView::depth(s.z)<89)a.stool(s);
    if(FloorView::depth(s.z)<94)a.chest(s);
    if(FloorView::depth(s.z)<95)a.bed(s);
    if(!away){
        if(s.bedTime>2 && !s.lampOn){
            auto p=view.mattress();
            a.aura({p.x+1,p.y-4},11,rgb(0xff4744),2);
        }
        a.dream(s);
    }
    a.playThings(s,away);
    a.at(view.pet);
    if(opening>0){
        for(int y=29;y<=96;++y){
            int x=145+R(1.5f*sinf(.24f*y+s.clock*5));
            if(!away){
                a.rect(x,y,W-x+8,1,metal);
                a.rect(x+5,y,10,1,deep);
            }
            a.rect(x-1,y,1+R(3*opening),1,rgb(0xffc4a3));
            a.px(x,y,pearl);
        }
        for(int i=0;i<8;++i){
            int k=(int(s.clock*24)+11*i)%60;
            a.px(141-k%13,94-k,pearl);
        }
    }
    a.foreground();a.heard(s);
}
void drawItem(Frame &f,int x,int y,unsigned code,bool sparkle){
    Art{f}.item(x,y,code,sparkle);
}
void sprite(Frame &f,const Life &s){
    f=Frame{};
    Art a{f};
    a.creature(s);
    a.cargo(s);
}
}
