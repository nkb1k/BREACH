    // Everything standing in the right-hand bay shares the cabinet's floor contact.
    void stationArt(const Life &s,unsigned which){
        auto &p=s.home.play;
        int x=View::cabinetX;
        float t=s.arrived;
        Color oak=rgb(0xb56a5b),honey=rgb(0xffbd64),foam=rgb(0x96f6e2),cloth=accent(s);
        contact(x-11,x+11,86,94);
        if(which==1){
            solid(x-11,x+11,86,94,0,8,oak,honey,rim);
            solid(x-11,x+11,86,94,8,26,rgb(0x152546),foam,metal);
            at(v.chest());
            for(int i=-9;i<=9;i++){
                int water=-22+R(i*s.home.gesture.lean*.25f+sinf(3*s.clock+i*.35f));
                rect(i,water,1,-9-water,rgb(0x197693));px(i,water,foam);
                px(i,-10,i%4?honey:pearl);
            }
            float a=1.4f*s.clock;
            int fx=R(6*sinf(a)),fy=-15+R(2*cosf(a*2));
            if(s.scene(Scene::Fish)&&t>1){
                float k=fmodf(t,2);
                for(int i=0;i<3;i++)px(-6+3*i,-26+R(6*k)+i,honey);
                fy-=2;
            }
            oval(fx,fy,3,2,rgb(0xff8852));px(fx,fy,pearl);
            int sign=cosf(a)<0?-1:1;
            rect(fx-sign*3,fy-1,1,3,honey);px(fx+sign*2,fy,ink);
            for(int i=0;i<3;i++)px(7-i,-11-(int(s.clock*4)+i*4)%9,foam);
            line(-8,-11,-7,-14,foam);px(-6,-15,foam);
        }else if(which==2||which==4){
            bool fridge=which==2;
            Color front=fridge?foam:oak;
            solid(x-10,x+10,85,94,0,32,front,pearl,mix(front,rim,5));
            at(v.chest());
            rect(-9,-22,19,1,metal);rect(-8,-27,5,2,rim);
            if(fridge){rect(4,-28,3,4,pearl);px(5,-28,honey);}
            else{rect(0,-21,1,19,rim);rect(3,-15,1,4,honey);}
            bool open=s.scene(fridge?Scene::Fridge:Scene::Dress);
            int w=open?R(17*ease(s.gestureTime(),.3f,1.3f)):0;
            if(w){
                rect(-9,-21,w,19,deep);
                if(fridge){
                    for(int i:{-14,-7})rect(-9,i,w,1,foam);
                    if(w>10){
                        rect(-7,-19,4,5,pearl);rect(-7,-19,4,2,rgb(0xe65664));
                        oval(0,-10,2,2,honey);px(1,-13,foam);
                    }
                }else if(w>11){
                    rect(-8,-19,w-2,1,honey);
                    for(int i:{-6,-2,2}){rect(i,-18,2,3,pearl);rect(i-1,-15,4,10,i==-6?cloth:i==2?honey:rgb(0xcf657a));}
                }
                rect(-10-w/3,-21,1+w/3,20,mix(front,rim,2));
                rect(-10-w/3,-21,1,20,ink);
            }
            rect(-7+w,-15,2,5,metal);
        }else{
            for(int i:{-1,1})edge(v.point(x+10*i,94),v.point(x,88,32),oak);
            solid(x-10,x+10,88,92,9,29,pearl,honey,oak);
            auto c=v.point(x,92,18);at(c);
            int hue=p.saved.picture?p.saved.picture-1:0;
            float u=s.scene(Scene::Paint)?ease(t,.6f,7.f):1.f;
            for(int i=-8;i<=8;i++)if(i+8<=16*u){
                rect(i,-8,1,9,paintFor(hue));rect(i,1,1,6,rgb(0x488c94));
                if(abs(i-4)<3)rect(i,-6,1,4-abs(i-4),honey);
                int j=abs(i+3)/2;
                rect(i,j-4,1,9-j,rim);if(j<2)px(i,j-4,pearl);
            }
            rect(-11,8,23,2,oak);
        }
    }
    void lounge(const Life &s){
        Color c=mix(accent(s),rgb(0xd86982),5);
        contact(76,119,80,94);
        solid(77,118,80,85,0,22,c,pearl,rim);
        solid(77,118,85,94,0,9,mix(c,rim,3),c,rim);
        for(int x:{77,112})solid(x,x+6,81,94,0,15,c,pearl,rim);
    }
    void windowLife(const Life &s){
        auto &p=s.home.play;auto &a=p.saved;
        at(v.window());
        int width=2+R(12*p.curtain);
        if(s.scene(Scene::Snow))width=2;
        Color c=mix(accent(s),rgb(0x643c74),5);
        for(int i=0;i<width;i++)for(int x:{13+i,49-i})
            rect(x,25,1,32-i%3,i%4?c:mix(c,pearl,3));
        rect(12,24,39,1,rim);rect(12,24,3,1,pearl);rect(48,24,3,1,pearl);
        if(s.scene(Scene::Snow)&&s.arrived>.5f){
            oval(30,39,9,9,rgb(0xc2e6ed));
            for(int i:{-3,3})if(s.arrived>1+i*.1f)rect(30+i,35,1,3,rim);
            for(int i=-5;i<=5;i++)if(s.arrived>2+.15f*i)px(30+i,44-i*i/7,rim);
        }
        if(a.growth){
            int y=51-a.growth;
            line(41,54,41,y,rgb(0x4aaa86));
            for(int i=0;i<a.growth;i++)oval(41+(i%2?2:-2),52-i,2,1,rgb(0x6ad991));
            if(a.growth>=4){
                for(int i:{-2,2}){oval(41+i,y,1,1,rgb(0xff919c));oval(41,y+i,1,1,pearl);}
                oval(41,y,1,1,rgb(0xffaf48));
            }
        }
        if(s.scene(Scene::Water)&&s.arrived>.5f){
            rect(29,41,6,5,rim);rect(35,42,4,1,pearl);
            for(int i=0;i<3;i++)px(38+i,43+(i*2+int(s.arrived*10))%7,pearl);
        }
        at(v.back);
        int x=61+R(p.swing*10);
        line(61,14,x,26,ink);rect(x-2,25,5,3,rim);rect(x-3,28,7,1,ink);
        rect(x-1,29,3,2,s.lampOn?pearl:metal);
        if(a.picture){
            for(int i=0;i<12;i++){
                rect(71+i,47,1,12,paintFor(a.picture-1));
                int j=abs(i-4)/2;rect(71+i,53+j,1,7-j,metal);
            }
            oval(79,50,2,2,pearl);
            // A tiny silhouette of the artist in the finished print.
            oval(75,56,3,2,ink);px(75,55,pearl);px(77,55,pearl);
            line(73,54,74,52,ink);px(74,52,rgb(0xf96463));
        }
    }
    void outfit(const Life &s,int x,int y,int ry){
        if(s.bedTime||s.nap>.6f)return;
        switch(s.home.play.saved.costume){
        case 1:rect(x-10,y-ry,21,3,rgb(0xc84959));rect(x-6,y-ry-5,13,5,rgb(0xf37461));
            oval(x+2,y-ry-6,2,2,pearl);break;
        case 2:rect(x-10,y+6,20,3,rgb(0xf59554));rect(x-9,y+9,4,6,rgb(0xe55161));break;
        case 3:for(int i:{-1,1})oval(x+4+i*3,y-ry,3,2,rgb(0xef75a5));
            px(x+4,y-ry,pearl);break;
        }
    }
    void pastime27(const Life &s,int x,int y){
        using S=Scene;
        if(s.act!=Act::Scene||!s.arrived)return;
        float t=s.arrived,u=ease(s.gestureTime(),0,.45f);
        auto &p=s.home.play;
        Color gold=rgb(0xffc366);
        if(s.scene(S::Water)||s.scene(S::Curtain)||s.scene(S::Snow)){
            auto w=v.window();
            int tx=w.x+(s.scene(S::Curtain)?48-R(12*p.curtain):s.scene(S::Water)?32:30+R(5*sinf(4*t)));
            int ty=w.y+(s.scene(S::Curtain)?46:s.scene(S::Water)?44:41+R(3*cosf(8*t)));
            reach(x,y,R((tx-origin.x)*256.f/zoom),R((ty-origin.y)*256.f/zoom),u,pearl);
        }
        if(s.scene(S::Fish)||s.scene(S::Paint)||s.scene(S::Fridge)||s.scene(S::Dress)){
            auto pt=v.point(127,94,19+4*sinf(t*5));
            int ax=pt.x-origin.x,ay=pt.y-origin.y;
            if(s.scene(S::Fridge)&&t>2){ax=x+10;ay=y+3;oval(ax,ay,4,3,gold);px(ax,ay-3,pearl);}
            if(s.scene(S::Paint)){line(ax,ay,ax+6,ay-4,pearl);px(ax+6,ay-4,accent(s));}
            reach(x,y,ax,ay,u,pearl);
        }
        if(s.scene(S::Sofa)&&p.gaming){
            item(x+2,y+7,0x62,false);
            for(int d:{-1,1})oval(x+2+d*6,y+9+R(d*sinf(14*t)),2,2,ink);
        }else if(s.scene(S::Sofa)){
            rect(x-8,y+4,17,8,ink);rect(x-7,y+5,15,6,pearl);
            rect(x,y+5,1,6,rim);rect(x+1,y+5,1+int(t*3)%6,1,gold);
        }
        if(s.scene(S::Blush)){
            for(int i:{-9,7})rect(x+i,y+2,4,2,rgb(0xfb7793));
            for(int i=0;i<4;i++)rect(x-4+i,y-17+i,8-2*i,1,rgb(0xff6688));
        }
        if(s.scene(S::Show)||s.scene(S::Explain)){
            int b=y-18+R(2*sinf(5*t));
            if(p.shown)item(x+12,b,p.shown,true);
            else if(p.snap==int(Act::Sleep)){rect(x+8,b,5,1,pearl);line(x+12,b,x+8,b+4,pearl);rect(x+8,b+4,5,1,pearl);}
            else{oval(x+14,b,6,4,pearl);px(x+14,b,ink);rect(x+13,b-2,2,4,ink);}
            if(s.scene(S::Explain)&&p.snap==int(Act::Desk)){
                auto d=v.desk();
                reach(x,y,d.x-origin.x-4,d.y-origin.y-22,u,pearl);
            }else reach(x,y,x+12,b+5,u,pearl);
        }
        if(s.scene(S::Dress)&&t>1&&t<2.4f){
            rect(x-9,y-12,19,3,gold);rect(x-5,y-16,11,4,rgb(0xe65a66));
        }
        if(s.scene(S::Decor)||s.scene(S::Secret))reach(x,y,x+12,y+6+R(4*sinf(6*t)),u,gold);
        if(s.scene(S::Loss)){
            float q=ease(t,.25f,1.25f);
            item(x+12+R(25*q),y+R(10*q-55*q*(1-q)),p.shown,false);
            for(int i=0;i<3;i++)line(x+5+i*4,y-13,x+7+i*5,y-18,rgb(0xfa5557));
        }
    }
    void playThings(const Life &s,bool away){
        auto &p=s.home.play;
        at({});
        // Only a fetch takes the ball through the seam.
        if(away&&p.trip==Trip::Ball)return;
        if(!away&&s.scene(Scene::Secret)&&s.arrived>0){
            surface(89,115,96,103,0,ink);
            float u=ease(s.gestureTime(),0,.8f);
            solid(89,115,96,97,0,1+11*u,rim,accent(s),metal);
            unsigned k=p.saved.treasure?p.saved.treasure:s.favourite();
            if(k){auto pt=v.point(102,100,8*u);item(pt.x,pt.y,k,true);}
        }
        if(!away&&p.trip==Trip::Parcel&&s.gaze<0){
            int x=R(s.x-21+(p.jam>0&&p.jam<5?3*sinf(25*s.clock):0));
            rect(x-13,68,27,25,ink);rect(x-12,69,25,23,rgb(0xca8151));
            rect(x-12,71,25,4,pearl);rect(x-2,69,4,23,rgb(0xffcb71));
            if(p.jam>0 && p.jam<5){
                int a=x-18-R(4*sinf(7*s.clock));
                for(int i:{-1,1})line(a,80,a+5,80+i*4,pearl);
            }
        }
        Offset q=v.point(p.ball,103,4+p.bounce);
        if(p.trip==Trip::Ball){
            if(s.gaze<0)q={R(s.x)-16,85};
            else q={R(std::max(p.ball,s.x+23)),R(95-p.bounce)};
        }
        if(p.trip!=Trip::Ball||s.gaze>0)oval(q.x,v.point(80,103).y,5,1,metal);
        oval(q.x,q.y,5,5,ink);oval(q.x,q.y,4,4,rgb(0xf56856));
        rect(q.x-3,q.y-1,7,2,rgb(0xffcb61));px(q.x-2,q.y-2,pearl);
    }
