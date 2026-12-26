    // Indoor colour and a small world on the other side of the window.
    void daylight(const Life &s){
        auto &time=s.home.time;
        int sun=R(time.sun()*8),amber=R(time.amber()*8);
        unsigned sky=time.sky();
        bool rain=time.rain(),snow=sky==LocalTime::Snow;
        bool covered=sky>=LocalTime::Overcast;
        if(time.live()&&!time.daytime)amber=0;
        if(!time.known&&!time.live()&&!rain)return;
        auto w=v.window();
        at(w);
        Color top=mix(rgb(0x252650),rgb(0x508bc4),sun);
        Color horizon=mix(rgb(0x665f99),rgb(0xc1ebec),sun);
        top=mix(top,rgb(0x85599c),amber);horizon=mix(horizon,rgb(0xff9961),amber);
        if(covered){top=mix(top,rgb(0x687990),4);horizon=mix(horizon,rgb(0xadb8c8),5);}
        if(rain){top=mix(top,deep,4);horizon=mix(horizon,rim,4);}
        for(int i=0;i<32;i++)rect(14,26+i,36,1,mix(top,horizon,i/4));
        int dx=v.sky.x-v.back.x,dy=v.sky.y-v.back.y;
        if(!sun)for(int i=0;i<16;i++)px(14+(i*17+32+dx)%35,26+(i*7+24+dy)%19,pearl);
        int x=26+dx+(sun?int((time.minute-330)*.014f):0),y=35+dy+(8-sun)/2+amber;
        for(int j=-6;j<=6;j++)for(int i=-6;i<=6;i++){
            int u=x+i,b=y+j,r=i*i+j*j;
            if(u<14||u>=50||b<26||b>=57||r>36)continue;
            Color disk=sun?rgb(0xfff2af):rgb(0xffe7ce);
            px(u,b,r>26?mix(disk,horizon,3):disk);
        }
        if(sky!=LocalTime::Clear){
            Color cloud=mix(top,horizon,5);
            for(int i=0;i<36;i++){
                int x=14+i,k=(i+int(s.clock*2))%24;
                int edge=covered?42:31;
                rect(x,26,1,edge-26+abs(k-12)/3,cloud);
                rect(x,26,1,4+abs(k-12)/3,top);
            }
        }
        for(int i=0;i<12;i++){
            int a=14+i*3,b=47+(7*i+43+dx)%8;
            rect(a,b,3,58-b,mix(deep,rim,2+sun/2));
            if(i%3==0)px(a+1,b+2,pearl);
        }
        if(sky==LocalTime::Fog){
            for(int j=0;j<5;j++){
                int a=14+(int(s.clock*3)+7*j)%14;
                rect(a,33+5*j,22,2,mix(horizon,pearl,2));
            }
        }
        if(snow){
            for(int i=0;i<22;i++){
                int a=16+(i*13+R(2*sinf(s.clock+i))+32)%32,b=27+(i*11+int(s.clock*(7+i%6)))%29;
                px(a,b,rgb(0xf8ffff));
                if(!(i%5)){rect(a-1,b,3,1,pearl);rect(a,b-1,1,3,pearl);}
            }
            rect(14,57,36,1,rgb(0xe5f6ff));
        }
        if(sky==LocalTime::Storm && fmodf(s.clock,8.f)<.5f){
            line(34,31,28,40,pearl);line(28,40,33,40,pearl);line(33,40,27,48,pearl);
        }
        if(rain){
            for(int i=0;i<17;i++){
                int a=15+i*13%34,b=26+(i*11+int(s.clock*(i%3?36:9)))%29;
                line(a,b,a-1,b+2,mix(horizon,pearl,i%3?3:6));
                if(!(i%3))px(a,b+2,deep);
            }
        }
        at({});
        if(sun&&!covered){
            Color beam=mix(rgb(0xffe6ac),rgb(0xff9258),amber);
            for(int j=0;j<44;j++){
                int b=w.y+60+j;
                if(unsigned(b)>=106)continue;
                int left=w.x+12+j*(12+amber)/12;
                for(int i=0;i<36;i++){
                    int a=left+i;
                    if(unsigned(a)>=W||i==14||i==15)continue;
                    int k=std::min(4,(43-j)/10+1);
                    if(i<3||i>32)k=1;
                    f.pixels[b][a]=mix(this->f.pixels[b][a],beam,k);
                }
            }
        }
    }
    void aura(Offset p,int r,Color c,int strength){
        for(int y=max(0,p.y-r);y<=min(H-1,p.y+r);y++)
            for(int x=max(0,p.x-r);x<=min(W-1,p.x+r);x++){
                int d=(x-p.x)*(x-p.x)+(y-p.y)*(y-p.y);
                if(d>=r*r)continue;
                int k=strength*(r*r-d)/(r*r);
                if(k)f.pixels[y][x]=mix(f.pixels[y][x],c,k);
            }
    }
    void decor(const Life &s){
        unsigned code=s.home.keeps.motif;
        if(!code && (s.home.play.saved.growth||s.scene(Scene::Water)))code=0x12;
        if(!code)return;
        auto c=paintFor(code);
        at(v.back);
        // A miniature framed print and a pot grown from the chosen icon colours.
        rect(68,44,18,19,ink);rect(69,45,16,17,rgb(0xb46951));
        // The print borrows a hue from the keepsake, never its silhouette.
        rect(70,46,14,15,pearl);
        bool night=s.home.time.dark();
        Color sky=night?rgb(0x342967):rgb(0x519cdb);
        Color glow=night?rgb(0xb77ed3):rgb(0xffb172);
        for(int k=0;k<10;k++)rect(71,47+k,12,1,mix(sky,glow,k*8/9));
        if(night){
            oval(79,50,2,2,pearl);oval(80,49,2,2,sky);
            px(72,49,pearl);px(75,51,pearl);px(81,53,pearl);
        }else{
            oval(79,51,2,2,rgb(0xffed96));rect(72,49,4,1,pearl);px(74,48,pearl);
        }
        Color lake=mix(night?rgb(0x405fbd):rgb(0x1599ba),c,3);
        for(int k=0;k<12;k++){
            int h=max(5-abs(3-k),3-abs(10-k));
            rect(71+k,57-h,1,h,night?deep:rgb(0x315381));
            if(abs(k-3)<2)px(71+k,57-h,pearl);
        }
        rect(71,57,12,3,lake);rect(77,57,4,1,glow);rect(78,59,2,1,pearl);
        rect(71,58,3,1,metal);px(82,59,metal);
        at(v.window());
        int x=41,y=58;
        rect(x-4,y-4,8,5,ink);rect(x-3,y-3,6,3,c);
        for(int i=-1;i<=1;i++){
            int a=x+i*4,b=y-9+2*abs(i);
            line(x,y-4,a,b,rgb(0x6bd294));
            oval(a,b,2,2,mix(rgb(0x76e193),c,2));px(a,b-1,pearl);
        }
    }
    void trinket(int x,int y,unsigned code){
        if(code==1){
            rect(x-3,y-6,6,7,ink);rect(x-2,y-5,4,5,pearl);
            rect(x-2,y-4,4,3,rgb(0x72c5df));rect(x+3,y-5,2,4,pearl);return;
        }
        rect(x-4,y-6,9,7,ink);rect(x-3,y-5,7,5,paintFor(code));
        if((code>>4)==4){rect(x-2,y-4,4,1,pearl);rect(x-2,y-2,5,1,pearl);}
        else {rect(x-1,y-4,3,3,pearl);px(x,y-3,rim);}
    }
    void loose(const Life &s){
        at({});
        int i=0;
        for(auto &p:s.home.objects){
            if(!p.code)continue;
            auto pos=v.point(p.x,p.d,p.h);
            if(s.scene(Scene::Tidy)&&!p.desk){
                float u=ease(s.arrived,.15f+i*.35f,1.1f+i*.35f);
                auto to=p.code==1?v.point(116,86,16):v.point(127,92,18);
                pos.x+=R((to.x-pos.x)*u);
                pos.y+=R((to.y-pos.y)*u-55*u*(1-u));
                ++i;
            }
            if(!p.desk && p.h<6){
                auto p0=v.point(p.x,p.d);oval(p0.x,p0.y,5,1,metal);
            }
            trinket(pos.x,pos.y,p.code);
        }
        if(s.home.keeps.hidden){
            auto p=v.point(49,96);
            rect(p.x-4,p.y,9,2,ink);px(p.x,p.y,paintFor(s.home.keeps.hidden));
        }
    }
    void dream(const Life &s){
        auto d=s.home.dream;
        if(d==Dream::None||s.bedTime<Life::tuckedTime||s.nap<.8f||s.reply!=Reply::None)return;
        at({});
        float t=s.arrived;
        // Give the room stretches of stillness during long sleep.
        if(t>12 && fmodf(t,90.f)>12)return;
        int x=73+v.walk().x,y=42+R(2*sinf(t*2))+v.walk().y;
        Color fog=d==Dream::Fright?rgb(0xff938f):rgb(0xffebce);
        oval(x-19,y+19,2,2,fog);oval(x-13,y+15,3,3,fog);
        if(t<1.5f)return;
        for(int i:{0,1}){
            Color c=i?fog:ink;
            oval(x,y,20-i,13-i,c);oval(x-14,y+2,10-i,9-i,c);oval(x+14,y+2,10-i,9-i,c);
        }
        int a=x+R(5*sinf(t*3)),b=y+R(2*cosf(4*t));
        auto tiny=[&](int u,int v){
            oval(u,v,6,5,ink);rect(u,v-1,1,2,pearl);rect(u+3,v-1,1,2,pearl);
            line(u-1,v-5,u+2,v-7,ink);rect(u+2,v-8,2,2,rgb(0xe54030));
        };
        if(d==Dream::Treasure){
            item(x+7,b,s.home.play.saved.latest,true);tiny(a-10,y+3);
        }else if(d==Dream::Cursor){
            for(int i=0;i<12;i++)rect(a+10-i,b+i,1,1+i/2,ink);
            for(int i=0;i<9;i++)rect(a+8-i,b+2+i,1,1+i/2,pearl);
            line(a+4,b+8,a+9,b+12,ink);line(a+4,b+7,a+9,b+11,pearl);
            tiny(a,b-3);
            for(int i=0;i<3;i++)rect(a-14-i,b-3+3*i,5,1,rgb(0xda827a));
        }else if(d==Dream::Picture){
            rect(x-13,y-9,27,19,ink);rect(x-12,y-8,25,17,paintFor(s.home.keeps.photo));
            oval(x+6,y-4,3,3,pearl);
            for(int i=-12;i<=12;i++)rect(x+i,y+abs(i+5)/2,1,9-abs(i+5)/2,rgb(0x427464));
            tiny(a,b+1);
        }else if(d==Dream::Petting){
            tiny(x,y+5);rect(a-8,y-8,20,5,rgb(0xe08a68));
            for(int i=0;i<4;i++)rect(a-9+i*4,y-5,3,4+i%2,rgb(0xf5ab85));
            px(a+11,y,ink);px(a+13,y,ink);px(a+12,y+1,ink);
        }else{
            tiny(a-5,b+2);oval(x+10,y,7,8,metal);
            for(int i:{-3,2})rect(x+10+i,y-2,2,3,rgb(0xff5540));
            for(int i=0;i<5;i++)rect(x+4+i*3,y+5,2,5,metal);
        }
    }
    void chores(const Life &s,int cx,int cy){
        using S=Scene;
        float t=s.arrived;
        if(s.home.gesture.tilt>.08f && !s.bedTime&&!s.seat&&!s.home.flight && !s.object() && !s.atGlass()){
            float q=s.home.gesture.lean;
            for(int i:{-1,1})reach(cx,cy,cx+i*19,cy+R(2+i*q*12),s.home.gesture.tilt,pearl);
        }
        if(s.home.nightmare>0){
            rect(cx+14,cy-15,2,5,pearl);rect(cx+14,cy-8,2,2,pearl);
        }
        if(!t || s.act!=Act::Scene)return;
        float u=ease(s.gestureTime(),0,.38f);
        if(s.scene(S::Brace)){
            auto p=s.studio.pieces[Studio::Desk]?v.point(91,88,6):v.point(63,95,5);
            for(int j:{-2,2})reach(cx,cy,p.x-origin.x,p.y-origin.y+j,u,pearl);
            rect(cx-10,cy-16,2,4,pearl);px(cx-9,cy-10,pearl);
        }
        if(s.scene(S::Push)){
            auto p=v.seat(s.home.stool);
            reach(cx,cy,p.x-origin.x,p.y-origin.y,u,pearl);
            if(t<2.9f)for(int j=0;j<3;j++)px(cx+16,cy-5+int(t*11+j*5)%9,pearl);
        }
        if(s.scene(S::Tidy))reach(cx,cy,cx+R(17*sinf(6*t)),cy+7+R(6*cosf(6*t)),u,pearl);
        if(s.scene(S::Hide)||s.scene(S::Reveal)){
            float f=ease(t,.5f,2.3f);
            if(s.scene(S::Reveal))f=1-f;
            auto target=v.point(49,96);
            int a=R((1-f)*(cx-9)+f*(target.x-origin.x));
            int b=R((1-f)*(cy+3)+f*(target.y-origin.y));
            reach(cx,cy,a,b,u,pearl);
            if(!s.home.done)trinket(a,b,s.scene(S::Hide)?s.favourite():s.home.keeps.hidden);
        }
    }
    void closeUp(const Life &s){
        using S=Scene;
        float f=s.home.glass,t=s.arrived;
        if(!f)return;
        int x=R(s.x),y=80;
        auto paw=[&](int u,int w){
            oval(u,w,4,4,rim);oval(u,w,3,3,ink);
            oval(u,w+1,2,1,rgb(0xea978d));
            for(int j=-1;j<=1;j++)px(u+j*2,w-2,rgb(0xffc6b0));
        };
        if(s.scene(S::Pillow)){
            rect(x-12,y+4,25,11,ink);rect(x-11,y+5,23,9,pearl);
            rect(x-10,y+11,21,2,accent(s));rect(x-2,y+7,5,1,rim);
            paw(x-10,y+9);paw(x+10,y+9);
            for(int i=0;i<2;i++){
                int a=x+13+i*5,b=y-8-i*6-R(sinf(t*3));
                rect(a,b,4,1,pearl);line(a+3,b,a,b+3,pearl);rect(a,b+3,4,1,pearl);
            }
        }else if(s.scene(S::Climb)){
            for(int i:{-1,1})paw(x+i*11,y-5+R(i*5*sinf(7*t)));
            for(int i=0;i<3;i++)px(x+14,y-11+i*4,pearl);
        }else if(s.scene(S::Knock)){
            for(int i=0;i<2;i++){
                float z=t-.6f*i-.5f;
                int ax=x+10-i*19;
                paw(ax,y+6-R(8*ease(z,0,.15f)*(1-ease(z,.16f,.35f))));
                if(z>.12f&&z<.39f)for(int j:{-1,1})line(ax+j*5,y-6,ax+j*8,y-10,pearl);
            }
        }else if(s.scene(S::Spy)){
            paw(x-9,y+10);paw(x+9,y+10);
        }else if(s.scene(S::Welcome)||s.scene(S::Reunion)){
            paw(x-10,y+7);paw(x+12+R(3*sinf(11*t)),y-4);
            for(int i:{-1,1})oval(x+10+i*2,y-13,2,2,rgb(0xff788c));
            for(int i=0;i<4;i++)rect(x+7+i,y-12+i,7-2*i,1,rgb(0xff788c));
        }else if(s.scene(S::Wait)){
            paw(x-8,y+10);paw(x+8,y+10);
            for(int i=0;i<3;i++)if(t>i*.6f)rect(x+12+i*3,y-8,2,2,pearl);
        }else if(s.scene(S::Glass)){
            paw(x-11,y+7);
            int ax=x+12,ay=y+5;
            if(t<1.6f){
                float pulse=fmodf(t*2,1.f);
                ay-=R(5*sinf(pulse*tau));
                if(pulse<.5f)for(int i:{-1,1})line(ax+i*5,ay-3,ax+i*7,ay-5,pearl);
            }else{
                int ox=x+15,oy=y-4;
                float wipe=ease(t,4.2f,5.55f),draw=ease(t,2.1f,4.1f);
                int r=R(11*ease(t,1.5f,2.15f));
                for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
                    if(i*i+j*j>r*r||i<22*wipe-11)continue;
                    int a=scaled(ox+i)+origin.x,b=scaled(oy+j)+origin.y;
                    if(unsigned(a)<W&&unsigned(b)<H)rect(ox+i,oy+j,1,1,mix(this->f.pixels[b][a],rgb(0xdfeaff),4));
                }
                for(int j=0;j<=R(draw*38);j++){
                    float a=tau*j/38;
                    float q=sinf(a);ax=ox+R(7*q*q*q);
                    ay=oy-R(5*cosf(a)-2*cosf(2*a)-cosf(3*a));
                    if(ax>=ox+R(22*wipe)-11){
                        rect(ax,ay,2,2,rgb(0xed5279));px(ax,ay,pearl);
                    }
                }
                if(t>=4.2f){ax=ox+R(22*wipe)-11;ay=oy+R(6*sinf(13*t));}
            }
            paw(ax,ay);
        }
        if(f>.7f){
            line(x-22,y-13,x-17,y-18,rgb(0x83bed5));
            line(x-23,y-10,x-19,y-14,rgb(0x83bed5));
        }
    }
    void visitorPlane(const Life &s){
        plane(s.z);
        float f=s.home.glass;
        if(f>0){
            int cx=R(s.x),sx=origin.x+scaled(cx),base=origin.y+scaled(95);
            int lift=s.scene(Scene::Climb)?R(24*ease(s.arrived,.3f,2.f)*(1-ease(s.arrived,3.3f,4.3f))):0;
            zoom+=R(f*190);
            origin={sx-scaled(cx),base-scaled(95)-lift};
        }
    }
