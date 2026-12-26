#pragma once
// A second click-through surface contains the ball or ephemeral chalk marks.
// Coordinates are local to the main display. Nothing is written to the desktop.
@interface PlayView : NSView
-(void)show:(const Walk&)w;
@end
@implementation PlayView {
    double x,y,target,t,draw;
    breach::Trip kind;
    bool held;
}
-(void)show:(const Walk&)w {
    kind=w.game;held=w.carrying;target=w.markX;
    x=w.ballX;y=w.ballY;t=w.elapsed;draw=w.interest;
    self.needsDisplay=YES;
}
-(void)drawRect:(NSRect)rect {
    CGContextClearRect(NSGraphicsContext.currentContext.CGContext,rect);
    auto block=[](double a,double b,int w,int h,unsigned c,double alpha=1.){
        [[NSColor colorWithSRGBRed:(c>>16)/255. green:((c>>8)&255)/255. blue:(c&255)/255. alpha:alpha] setFill];
        NSRectFill(NSMakeRect(round(a),round(b),w,h));
    };
    if(kind==breach::Trip::Ball&&!held){
        block(x-10,1,20,3,0x241a3d,.34);
        for(int i=-5;i<=5;i++){
            int n=int(std::sqrt(30-i*i));
            block(x-2*n-2,y+i*2,4*n+4,2,0x261f40);
            if(n>2)block(x-2*n,y+i*2,4*n,2,abs(i)<=1?0xffcb61:0xf56856);
        }
        block(x-5,y+4,4,3,0xffefbf);
    }else if(kind==breach::Trip::Parcel&&!held){
        block(target+21,1,60,52,0x221b38);block(target+23,3,56,48,0xcb8151);
        block(target+23,36,56,9,0xffefbf);block(target+46,3,10,48,0xffcb71);
        block(target+30,10,13,10,0xffefbf);block(target+32,14,8,2,0x674462);
    }else if(kind==breach::Trip::Sketch){
        for(int i=0;i*38<target-15;i++){
            double dt=t-(96+i*38)/245.;
            if(dt<0||dt>3)continue;
            double a=(3-dt)*.26,px=i*38,py=i%2?8:18;
            block(px,py,9,6,0xffb391,a);
            for(int j=-1;j<=1;j++)block(px+3+j*5,py+8-abs(j)*2,3,3,0xffefbf,a);
        }
        for(int i=0;i<80*std::min(1.,draw/2.7);i++){
            double u=i*6.283185/80,s=sin(u);
            double ax=target+70+33*s*s*s,ay=59+2*(13*cos(u)-5*cos(2*u)-2*cos(3*u)-cos(4*u));
            block(ax,ay,5,5,0xfb7995,std::clamp(4.6-draw,0.,1.));
            block(ax+1,ay+2,2,2,0xfff4c8,std::clamp(4.6-draw,0.,1.));
        }
    }
}
@end
