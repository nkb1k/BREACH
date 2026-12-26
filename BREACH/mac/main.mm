#import <AppKit/AppKit.h>
#include "port.h"
#include "scene.h"
#include "desktop_art.h"
#include "treasures.h"
#include "palette.h"
#include "presence.h"
#include <string>
#include <cerrno>

static double now(){return NSProcessInfo.processInfo.systemUptime;}
static void report(NSString *msg){
    // Keep voice and connection diagnostics available after long sessions.
    static unsigned lines=0;
    if(lines<5000)++lines;
    else if([msg containsString:@"BREACH: uptime_ms="]||[msg containsString:@"BREACH: room="]||
            [msg containsString:@"BREACH: home="]||[msg containsString:@"audio_frames="]||
            [msg containsString:@"BREACH: output volume="]||[msg containsString:@"play27 phase=H trip=0"])return;
    fprintf(stderr,"%.3f %s\n",now(),msg.UTF8String);
    fflush(stderr);
}
#include "weather.h"
constexpr int size=88, halfPanel=128;
@interface PetPanel : NSPanel
@end
@implementation PetPanel
-(NSRect)constrainFrameRect:(NSRect)rect toScreen:(NSScreen*)screen {
    (void)screen;
    return rect; // transparent padding may extend past the menubar or Dock
}
@end
@interface PetView : NSView
-(void)showWalk:(const Walk&)motion clip:(double)left;
@end
@implementation PetView {
    NSBitmapImageRep *bitmap;
    breach::Frame frame;
    double rotation;
    double clipLeft;
    double affection;
    double seconds;
}
-(instancetype)initWithFrame:(NSRect)rect {
    if((self=[super initWithFrame:rect])){
        bitmap=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil pixelsWide:size pixelsHigh:size
             bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace
             bitmapFormat:NSBitmapFormatAlphaNonpremultiplied bytesPerRow:size*4 bitsPerPixel:32];
    }
    return self;
}
-(void)showWalk:(const Walk&)motion clip:(double)left {
    desktopFrame(frame,motion);
    rotation=motion.angle;
    clipLeft=left;
    affection=motion.pose.bliss;
    seconds=motion.elapsed;
    auto *dest=bitmap.bitmapData;
    for(int y=0;y<size;++y)for(int x=0;x<size;++x){
        int i=y+14,j=x+36;
        uint16_t c=frame.pixels[i][j];
        auto *p=dest+4*(y*size+x);
        p[0]=(c>>11)*255/31;p[1]=((c>>5)&63)*255/63;p[2]=(c&31)*255/31;
        p[3]=c?255:0;
        if(y>=80 && (c==0x41cb || c==0x2149))
            p[3]=motion.y<=30||motion.mode==Walk::M::Perch?92:0;
        // A faint moonlit edge keeps dark fur legible on dark wallpaper.
        if(!c && y<80 && (frame.pixels[i-1][j]||frame.pixels[i+1][j]||
                           frame.pixels[i][j-1]||frame.pixels[i][j+1])){
            p[0]=182;p[1]=180;p[2]=234;p[3]=125;
        }

    }
    [self setNeedsDisplay:YES];
}
-(void)drawRect:(NSRect)dirty {
    (void)dirty;
    CGContextRef ctx=NSGraphicsContext.currentContext.CGContext;
    CGContextClearRect(ctx,self.bounds);
    CGContextSaveGState(ctx);
    if(clipLeft>0)CGContextClipToRect(ctx,CGRectMake(clipLeft,0,2*halfPanel,2*halfPanel));
    CGContextTranslateCTM(ctx,halfPanel,halfPanel);
    CGContextRotateCTM(ctx,rotation*M_PI/180.);
    [NSGraphicsContext currentContext].imageInterpolation=NSImageInterpolationNone;
    [bitmap drawInRect:NSMakeRect(-size,-43,size*2,size*2) fromRect:NSMakeRect(0,0,size,size) operation:NSCompositingOperationCopy
        fraction:1 respectFlipped:NO hints:nil];
    if(affection>.43){
        const int rows[]={54,127,127,62,28,8};
        [[NSColor colorWithSRGBRed:1 green:.34 blue:.39 alpha:affection] setFill];
        for(int i=0;i<6;++i)for(int j=0;j<7;++j)if(rows[i]&(1<<j))
            NSRectFill(NSMakeRect(-48+2*j,53-2*i+round(4*sin(seconds*5)),2,2));
    }
    CGContextRestoreGState(ctx);
}
@end

#include "playroom.h"
@interface Bridge : NSObject<NSApplicationDelegate>
@end
@implementation Bridge {
    NSStatusItem *item;
    NSMenuItem *status,*action,*autoItem,*followItem,*shelfItem,*stealItem,*collectItem;
    NSMutableArray<NSMenuItem*> *homeActions;
    ActivityClock activityClock;
    bool syncActivity;
    WindowWeather *sky;
    unsigned weather,pendingScene;
    double nextHome;
    NSMenuItem *diaryItem,*paletteItem,*dyeItem;
    unsigned skyTone,prizeTone,roomTone;
    bool dyes,colourVisit;
    unsigned traits,encounters;
    bool hasDiary,writable;
    std::vector<Find> finds;
    bool collect,scanBusy,forceCollect,capable,pendingPlan,pendingEarly;
    unsigned shelf,restore;
    NSPanel *panel;
    PetView *view;
    NSPanel *toys;
    PlayView *toyView;
    bool modern;
    unsigned journey;
    NSTimer *timer;
    int fd;
    unsigned session,trip;
    char phase;
    double lastTick,lastRx,nextTx,retry,refreshAt;
    bool automatic,request,recall,active,suspended,announced,follow,visitOnConnect,glassOnConnect;
    Walk walk;
    Outings outings;
    NSMutableArray<NSMenuItem*> *desktopActions;
    Walk::Aim invitation;
    bool extended,locked,restTime;
    double nextWave;
    breach::Presence presence;
    std::string line;
}
-(void)applicationDidFinishLaunching:(NSNotification*)note {
    (void)note;
    fd=-1;session=arc4random()|1;
    NSUserDefaults *settings=NSUserDefaults.standardUserDefaults;
    automatic=![settings boolForKey:@"noAutoTrips"];
    follow=![settings boolForKey:@"noPointerFollow"];
    collect=![settings boolForKey:@"noAutoCollect"];
    glassOnConnect=[NSProcessInfo.processInfo.arguments containsObject:@"--glass"];
    visitOnConnect=[NSProcessInfo.processInfo.arguments containsObject:@"--visit"];
    colourVisit=[NSProcessInfo.processInfo.arguments containsObject:@"--colour-visit"];
    invitation=Walk::Aim::None;
    nextWave=now()+600;
    if([NSProcessInfo.processInfo.arguments containsObject:@"--gift-visit"]){
        invitation=Walk::Aim::Gift;visitOnConnect=true;
    }
    visitOnConnect|=colourVisit;
    item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    item.button.title=@"隙";
    item.button.toolTip=@"越界 · USB";
    NSMenu *menu=[NSMenu new];
    menu.autoenablesItems=NO;
    status=[menu addItemWithTitle:@"等待设备" action:NULL keyEquivalent:@""];
    status.enabled=NO;
    [menu addItem:[NSMenuItem separatorItem]];
    action=[menu addItemWithTitle:@"现在出门" action:@selector(toggleTrip:) keyEquivalent:@""];
    action.enabled=NO; action.target=self;
    autoItem=[menu addItemWithTitle:@"自动出门" action:@selector(toggleAuto:) keyEquivalent:@""];
    autoItem.state=automatic?NSControlStateValueOn:NSControlStateValueOff;autoItem.target=self;
    [menu addItem:[NSMenuItem separatorItem]];
    [menu addItemWithTitle:@"退出越界" action:@selector(terminate:) keyEquivalent:@"q"].target=NSApp;
    item.menu=menu;
    followItem=[menu insertItemWithTitle:@"追逐鼠标" action:@selector(toggleFollow:) keyEquivalent:@"" atIndex:4];
    followItem.state=follow?NSControlStateValueOn:NSControlStateValueOff;followItem.target=self;
    shelfItem=[menu insertItemWithTitle:@"小屋收藏架" action:NULL keyEquivalent:@"" atIndex:2];
    shelfItem.enabled=NO;
    collectItem=[menu insertItemWithTitle:@"自动收集摆件" action:@selector(toggleCollect:) keyEquivalent:@"" atIndex:6];
    collectItem.target=self;collectItem.state=collect?NSControlStateValueOn:NSControlStateValueOff;
    stealItem=[menu insertItemWithTitle:@"带件东西回来" action:@selector(steal:) keyEquivalent:@"" atIndex:4];
    stealItem.target=self;stealItem.enabled=NO;
    diaryItem=[menu insertItemWithTitle:@"相处记忆 · 等待小智" action:NULL keyEquivalent:@"" atIndex:3];
    diaryItem.enabled=NO;
    paletteItem=[menu insertItemWithTitle:@"小屋配色 · 等待小智" action:NULL keyEquivalent:@"" atIndex:4];
    paletteItem.enabled=NO;
    dyeItem=[menu insertItemWithTitle:@"散步时从壁纸和图标取色" action:@selector(toggleDyes:) keyEquivalent:@"" atIndex:9];
    dyes=![NSUserDefaults.standardUserDefaults boolForKey:@"noDesktopDyes"];
    dyeItem.target=self;dyeItem.state=dyes?NSControlStateValueOn:NSControlStateValueOff;
    [self setupHome:menu];
    NSMenuItem *root=[menu insertItemWithTitle:@"桌面生活" action:NULL keyEquivalent:@"" atIndex:6];
    NSMenu *visits=[NSMenu new];visits.autoenablesItems=NO;root.submenu=visits;
    desktopActions=[NSMutableArray array];
    for(NSString *title in @[@"趴在窗边陪我",@"来玩躲猫猫",@"在桌角睡一会",@"过来挥挥手",@"带收藏来给我看"]){
        NSMenuItem *button=[visits addItemWithTitle:title action:@selector(visit:) keyEquivalent:@""];
        button.target=self;button.tag=int(Walk::Aim::Company)+desktopActions.count;
        button.enabled=NO;[desktopActions addObject:button];
    }
    [visits addItem:NSMenuItem.separatorItem];
    for(NSString *title in @[@"跨屏追球",@"搬一个大箱子",@"留下脚印和涂鸦"]){
        NSMenuItem *button=[visits addItemWithTitle:title action:@selector(invite:) keyEquivalent:@""];
        button.tag=40+visits.numberOfItems-7;button.target=self;button.enabled=NO;
        [homeActions addObject:button];
    }
    shelf=(unsigned)[NSUserDefaults.standardUserDefaults integerForKey:@"shelf5"];
    if(!breach::Keepsakes::validShelf(shelf))shelf=0;
    [self refreshShelf];
    NSRect box=NSMakeRect(0,0,halfPanel*2,halfPanel*2);
    panel=[[PetPanel alloc] initWithContentRect:box styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
    panel.title=@"越界 · 隙";
    panel.opaque=NO;panel.backgroundColor=NSColor.clearColor;panel.hasShadow=NO;
    panel.ignoresMouseEvents=YES;panel.hidesOnDeactivate=NO;panel.level=NSFloatingWindowLevel;
    panel.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorIgnoresCycle;
    panel.animationBehavior=NSWindowAnimationBehaviorNone;
    view=[[PetView alloc] initWithFrame:box];panel.contentView=view;
    toys=[[PetPanel alloc] initWithContentRect:NSMakeRect(0,0,880,210)
        styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
    toys.ignoresMouseEvents=YES;toys.opaque=NO;toys.backgroundColor=NSColor.clearColor;
    toys.hasShadow=NO;toys.level=NSFloatingWindowLevel;toys.hidesOnDeactivate=NO;
    toys.collectionBehavior=panel.collectionBehavior;toys.animationBehavior=NSWindowAnimationBehaviorNone;
    toyView=[[PlayView alloc] initWithFrame:toys.contentView.bounds];toys.contentView=toyView;
    NSNotificationCenter *nc=NSWorkspace.sharedWorkspace.notificationCenter;
    [nc addObserver:self selector:@selector(sleep:) name:NSWorkspaceWillSleepNotification object:nil];
    [nc addObserver:self selector:@selector(wake:) name:NSWorkspaceDidWakeNotification object:nil];
    lastTick=now();
    timer=[NSTimer timerWithTimeInterval:1./30 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    report(@"越界 027 ready");
}
-(void)setupHome:(NSMenu*)menu {
    NSMenuItem *root=[menu insertItemWithTitle:@"小屋生活" action:NULL keyEquivalent:@"" atIndex:5];
    NSMenu *home=[NSMenu new];home.autoenablesItems=NO;root.submenu=home;
    NSUserDefaults *settings=NSUserDefaults.standardUserDefaults;
    weather=(unsigned)[settings integerForKey:@"weather21"]%3;
    syncActivity=![settings boolForKey:@"private20"];
    NSMenuItem *activity=[home addItemWithTitle:@"根据 Mac 忙闲陪伴我" action:@selector(toggleActivity:) keyEquivalent:@""];
    activity.target=self;activity.state=syncActivity?NSControlStateValueOn:NSControlStateValueOff;
    activity.toolTip=@"仅同步活跃、长时间工作或离开状态，不读取按键内容。";
    for(NSString *title in @[@"窗外 · 实时天气",@"窗外 · 晴",@"窗外 · 雨"]){
        NSMenuItem *option=[home addItemWithTitle:title action:@selector(weather:) keyEquivalent:@""];
        option.target=self;option.tag=home.numberOfItems-2;
        option.state=option.tag==weather?NSControlStateValueOn:NSControlStateValueOff;
    }
    [home addItem:[NSMenuItem separatorItem]];
    sky=[WindowWeather new];[sky install:home live:!weather];
    [home addItem:[NSMenuItem separatorItem]];
    NSArray *titles=@[@"到玻璃前画颗心",@"试着爬出屏幕",@"挪一挪凳子",@"收拾散落的小物",@"把宝贝藏进床底",@"翻找床底的宝贝",@"做个好梦",@"去窗边看看",@"抱枕头来催睡"];
    homeActions=[NSMutableArray array];
    for(NSString *title in titles){
        NSMenuItem *button=[home addItemWithTitle:title action:@selector(invite:) keyEquivalent:@""];
        button.target=self;button.tag=homeActions.count+1;button.enabled=NO;
        [homeActions addObject:button];
    }
    NSMenuItem *extra=[home addItemWithTitle:@"隙的新生活" action:NULL keyEquivalent:@""];
    NSMenu *more=[NSMenu new];more.autoenablesItems=NO;extra.submenu=more;
    NSInteger tag=NSInteger(breach::Scene::Fish);
    for(NSString *title in @[@"喂鱼",@"给花浇水",@"从冰箱拿点心",@"在沙发上休息",@"拉开或合上窗帘",@"画一幅画",@"换件衣服",@"打开地板暗格",@"重新布置小屋",@"敲两下玻璃",@"偷偷看我",@"夸它可爱",@"看看宝贝",@"在做什么",@"在窗上画笑脸"]){
        NSMenuItem *b=[more addItemWithTitle:title action:@selector(invite:) keyEquivalent:@""];
        b.target=self;b.tag=tag++;b.enabled=NO;[homeActions addObject:b];
    }
}
-(void)toggleActivity:(NSMenuItem*)button {
    syncActivity=!syncActivity;
    [NSUserDefaults.standardUserDefaults setBool:!syncActivity forKey:@"private20"];
    button.state=syncActivity?NSControlStateValueOn:NSControlStateValueOff;
    nextHome=0;
}
-(void)weather:(NSMenuItem*)sender {
    weather=(unsigned)sender.tag;
    [sky enable:!weather];
    for(NSMenuItem *it in sender.menu.itemArray)
        if(it.action==@selector(weather:))it.state=it==sender?NSControlStateValueOn:NSControlStateValueOff;
    [NSUserDefaults.standardUserDefaults setInteger:weather forKey:@"weather21"];
    nextHome=0;
}
-(void)invite:(NSMenuItem*)sender {
    if(phase!='H')return;
    pendingScene=(unsigned)sender.tag;
    if(modern)[self send:'U'];
    report([NSString stringWithFormat:@"invite=%u %@",pendingScene,sender.title]);
    [self send:'V'];
}
-(unsigned)environment {
    NSDate *date=NSDate.date;
    NSCalendar *cal=[[NSCalendar alloc] initWithCalendarIdentifier:NSCalendarIdentifierGregorian];
    cal.timeZone=NSTimeZone.localTimeZone;
    NSDateComponents *c=[cal components:NSCalendarUnitHour|NSCalendarUnitMinute fromDate:date];
    NSInteger local=(NSInteger)date.timeIntervalSince1970+[cal.timeZone secondsFromGMTForDate:date];
    double idle=syncActivity?CGEventSourceSecondsSinceLastEventType(kCGEventSourceStateCombinedSessionState,kCGAnyInputEventType):0;
    auto p=activityClock.read(now(),idle,syncActivity);
    breach::LocalTime clock;
    clock.minute=int(c.hour*60+c.minute);clock.known=true;
    if(active&&walk.extended()&&phase=='M'&&
       ((p==breach::Presence::Away&&presence!=p)||(clock.restTime()&&!restTime)))recall=true;
    presence=p;restTime=clock.restTime();
    return ActivityClock::packet(unsigned(c.hour*60+c.minute),unsigned(local/86400),weather,p);
}
-(void)refreshDiary {
    unsigned bond=traits&255,play=(traits>>8)&255,wary=(traits>>16)&255,fav=traits>>24;
    NSString *tone=encounters?@"慢慢熟悉你":@"初次相识";
    if(bond>=10 && bond>=play && bond>=wary)tone=bond>=45?@"很黏你":@"喜欢亲近你";
    else if(play>=10 && play>=wary)tone=play>=45?@"精力旺盛的玩伴":@"爱跟你玩";
    else if(wary>=10)tone=wary>=45?@"容易受惊":@"有点怕生";
    NSString *favourite=fav?[@"偏爱" stringByAppendingString:propName(fav<<4)]:@"还在探索";
    diaryItem.title=[NSString stringWithFormat:@"%@ · %@ · %@（%u）",
        writable?@"相处记忆":@"仅本次记忆",tone,favourite,encounters];
    diaryItem.toolTip=[NSString stringWithFormat:@"记住了 %u 次互动。亲近 %u，玩心 %u，警惕 %u",encounters,bond,play,wary];
    report([NSString stringWithFormat:@"memory=%08x interactions=%u persistent=%d",traits,encounters,writable]);
}
-(void)refreshShelf {
    NSMutableArray *titles=[NSMutableArray array];
    for(unsigned v=shelf;v;v>>=8)[titles addObject:propName(v&255)];
    shelfItem.title=shelf?[NSString stringWithFormat:@"收藏 · %@",[titles componentsJoinedByString:@" / "]]:@"收藏架还是空的";
}
-(void)toggleDyes:(id)sender {
    (void)sender;dyes=!dyes;
    [NSUserDefaults.standardUserDefaults setBool:!dyes forKey:@"noDesktopDyes"];
    dyeItem.state=dyes?NSControlStateValueOn:NSControlStateValueOff;
    skyTone=prizeTone=0;
}
-(void)seeWallpaper {
    skyTone=prizeTone=0;
    if(!dyes)return;
    NSURL *url=[NSWorkspace.sharedWorkspace desktopImageURLForScreen:NSScreen.screens.firstObject];
    unsigned visit=trip,client=session;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        unsigned tone=wallpaperTone(url);
        dispatch_async(dispatch_get_main_queue(),^{
            if(self->dyes&&visit==self->trip&&client==self->session&&self->active){
                self->skyTone=tone;
                report([NSString stringWithFormat:@"wallpaper palette=%03x",tone]);
            }
        });
    });
}
-(void)scan {
    if(scanBusy)return;
    scanBusy=true;finds.clear();
    unsigned visit=trip,client=session;
    bool sample=dyes;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        NSMutableArray<NSURL*> *urls=[NSMutableArray array];
        auto result=deskItems(urls);
        // Inspect a bounded rotating sample of Finder icons, never file contents.
        if(sample)for(size_t k=0;k<std::min<size_t>(12,result.size());k++){
            size_t i=(visit+k)%result.size();
            result[i].hue=iconTone(urls[i]);
        }
        dispatch_async(dispatch_get_main_queue(),^{
            self->scanBusy=false;
            if(visit!=self->trip||client!=self->session||!self->active)return;
            self->finds=result;
            report([NSString stringWithFormat:@"desktop props available=%zu",result.size()]);
        });
    });
}
-(void)planTrip:(BOOL)early {
    pendingPlan=false;
    if(!capable||walk.returning||walk.mode==Walk::M::Seek||walk.mode==Walk::M::Lift)return;
    // Finder access may still be pending on first launch. Keep animating and
    // servicing USB while we wait, then use the stage if access never arrives.
    if(scanBusy && walk.elapsed<7){
        pendingPlan=true;pendingEarly=early;return;
    }
    Find f=chooseProp(finds,shelf,trip,traits>>24,dyes?roomTone&15:0);
    if(!early && !f.code)return;
    NSRect area=NSScreen.screens.firstObject.visibleFrame;
    NSRect screen=NSScreen.screens.firstObject.frame;
    double x=NSMaxX(screen)-NSMinX(area)-f.right;
    double y=NSMaxY(screen)-NSMinY(area)-f.top;
    bool located=f.right&&x>50&&x<area.size.width&&y>=0&&y<area.size.height;
    if(!located){x=area.size.width*.79;y=area.size.height*.48;}
    if(!f.code)f.code=128+trip%16;
    prizeTone=dyes?f.hue:0;
    if(prizeTone)f.code=(f.code&~7u)|(prizeTone-1);
    walk.plan(f.code,x,y,early);
    outings.emptyTrips=0;
    report([NSString stringWithFormat:@"planned %@ position=%@",propName(f.code),located?@"layout":@"stage"]);
}
-(void)steal:(id)sender {
    (void)sender;
    if(phase=='H'){request=true;forceCollect=true;nextTx=0;}
    else if(active){[self scan];[self planTrip:YES];}
}
-(void)toggleCollect:(id)sender {
    (void)sender;collect=!collect;
    [NSUserDefaults.standardUserDefaults setBool:!collect forKey:@"noAutoCollect"];
    if(!collect)pendingPlan=forceCollect=false;
    collectItem.state=collect?NSControlStateValueOn:NSControlStateValueOff;
    if(!collect&&!walk.returning){walk.prize=0; if(walk.mode==Walk::M::Seek||walk.mode==Walk::M::Lift)walk.change(Walk::M::Fall);}
}
-(void)toggleFollow:(id)sender {
    (void)sender;follow=!follow;
    [NSUserDefaults.standardUserDefaults setBool:!follow forKey:@"noPointerFollow"];
    followItem.state=follow?NSControlStateValueOn:NSControlStateValueOff;
}
-(void)toggleAuto:(id)sender {
    (void)sender;automatic=!automatic;
    [NSUserDefaults.standardUserDefaults setBool:!automatic forKey:@"noAutoTrips"];
    if(automatic)outings.home(now(),arc4random_uniform(1000000)/1000000.);
    autoItem.state=automatic?NSControlStateValueOn:NSControlStateValueOff;
    nextTx=0;
}
-(void)visit:(NSMenuItem*)sender {
    if(phase!='H'||locked)return;
    invitation=Walk::Aim(sender.tag);
    request=true;forceCollect=false;nextTx=0;
}
-(void)toggleTrip:(id)sender {
    (void)sender;
    if(phase=='H')request=true;
    else if(active)recall=true;
    nextTx=0;
}
-(void)disconnect {
    [toys orderOut:nil];modern=false;journey=0;
    [panel orderOut:nil];
    if(fd>=0){close(fd);fd=-1;report(@"USB closed");}
    for(NSMenuItem *button in homeActions)button.enabled=NO;
    for(NSMenuItem *button in desktopActions)button.enabled=NO;
    invitation=Walk::Aim::None;extended=locked=false;
    active=recall=request=pendingPlan=forceCollect=false;phase=0;trip=0;line.clear();
    outings.allowAt=0;
    traits=encounters=0;hasDiary=writable=false;
    paletteItem.title=@"小屋配色 · 等待小智";roomTone=0;
    diaryItem.title=@"相处记忆 · 等待小智";diaryItem.toolTip=nil;
    capable=false;restore=0;stealItem.enabled=NO;
    status.title=@"等待设备";action.enabled=NO;action.title=@"现在出门";
    session=arc4random()|1;retry=now()+1;
}
-(void)sleep:(NSNotification*)n {(void)n;suspended=true;[self disconnect];}
-(void)wake:(NSNotification*)n {(void)n;suspended=false;retry=0;[sky refresh];}
-(void)applicationWillTerminate:(NSNotification*)n {
    (void)n;[panel orderOut:nil];
    if(active)[self send:'D'];
    [self disconnect];
}
-(void)send:(char)cmd {
    if(fd<0)return;
    char buf[64];
    int len=snprintf(buf,sizeof(buf),"X3 %08x %08x %c\n",session,trip,cmd);
    if(cmd=='D' && walk.finished && walk.pose.loot.carry)
        len=snprintf(buf,sizeof(buf),"X3 %08x %08x D %02x\n",session,trip,unsigned(walk.pose.loot.carry));
    if(cmd=='D' && walk.finished && walk.carrying && walk.game==breach::Trip::Parcel)
        len=snprintf(buf,sizeof(buf),"X3 %08x %08x D 2702\n",session,trip);
    if(cmd=='T'){
        unsigned value=skyTone|((walk.pose.loot.carry?prizeTone:0)<<4);
        if(!dyes||!value)return;
        len=snprintf(buf,sizeof(buf),"X3 %08x %08x T %03x\n",session,trip,value);
    }
    if(cmd=='E'||cmd=='V'||cmd=='W')
        len=snprintf(buf,sizeof(buf),"X3 %08x %08x %c %08x\n",session,trip,cmd,cmd=='E'?[self environment]:cmd=='W'?[sky packet]:pendingScene);
    if(cmd=='S')len=snprintf(buf,sizeof(buf),"X3 %08x %08x S %08x\n",session,trip,restore);
    if(cmd=='K')len=snprintf(buf,sizeof(buf),"X3 %08x %08x K %u\n",session,trip,unsigned(walk.x>walk.world.width*.5));
    if(cmd=='B')len=snprintf(buf,sizeof(buf),"X3 %08x %08x B %02x\n",session,trip,walk.evidence);
    auto n=write(fd,buf,len);
    if(n<0 && errno!=EAGAIN && errno!=EINTR)[self disconnect];
}
-(void)parse:(const char*)s {
    if(strstr(s,"BREACH: play27 ")||strstr(s,"BREACH: output ")||strstr(s,"BREACH: control=")||strstr(s,"BREACH: voice key=")||strstr(s,"BREACH: uptime_ms=")||strstr(s,"BREACH: memory ")||strstr(s,"BREACH: home=")||strstr(s,"BREACH: room="))report([NSString stringWithUTF8String:s]?:@"telemetry");
    unsigned game=0,bias=4,hat=0,stage=0;
    unsigned client,id,energy,stride,clock,items=0,cargo=0;
    unsigned summary=0,count=0,persistent=0,palette=0,version=0,lock=0;
    char p;
    int fields=sscanf(s,"X3 %8x %8x %c %u %u %u %8x %2x %8x %u %u %3x %u %u %u %u %u %u",&client,&id,&p,&energy,&stride,&clock,&items,&cargo,&summary,&count,&persistent,&palette,&version,&lock,&game,&bias,&hat,&stage);
    if(fields<6 ||
       client!=session || !strchr("HOMCI",p) || energy>100)return;
    lastRx=now();
    capable=fields>=8;
    extended=fields>=14&&version>=24;
    modern=fields==18&&version>=27;
    journey=modern&&game<=3?game:0;
    locked=extended&&lock;
    if(locked){[panel orderOut:nil];[toys orderOut:nil];}
    if(locked){visitOnConnect=request=forceCollect=false;invitation=Walk::Aim::None;}
    if(fields>=12 && palette<=0x108 && (palette&255)<=8){
        if(roomTone!=palette || !hasDiary){
            roomTone=palette;
            paletteItem.title=palette?[NSString stringWithFormat:@"小屋配色 · %@ · %@",toneName(palette),
                palette&256?@"夜灯":@"晴光"]:@"小屋配色 · 等隙带回颜色";
            report([NSString stringWithFormat:@"room palette confirmed=%03x",palette]);
        }
    }
    if(fields>=11 && (summary>>24)<=8 && (summary&255)<=100 && ((summary>>8)&255)<=100 &&
       ((summary>>16)&255)<=100 && (!hasDiary || summary!=traits || count!=encounters || persistent!=writable)){
        hasDiary=true;traits=summary;encounters=count;writable=persistent;
        [self refreshDiary];
    }
    if(capable && breach::Keepsakes::validShelf(items)){
        restore=(p=='H'&&!items)?shelf:0;
        if(items&&shelf!=items){
            shelf=items;
            [NSUserDefaults.standardUserDefaults setInteger:shelf forKey:@"shelf5"];
            [self refreshShelf];
            report([NSString stringWithFormat:@"board confirmed shelf=%08x %@",shelf,propName(shelf&255)]);
        }
    }
    bool atHome=p=='H'&&!locked;
    for(NSMenuItem *button in homeActions)button.enabled=atHome&&(modern||button.tag<=9);
    for(NSMenuItem *button in desktopActions){
        auto aim=Walk::Aim(button.tag);
        button.enabled=atHome&&extended&&(aim!=Walk::Aim::Wave||follow)&&(aim!=Walk::Aim::Gift||shelf);
    }
    if(p=='H'){
        action.enabled=atHome;
        status.title=locked?@"已锁屏 · 按 B 键唤醒":@"在小屋里";
    }
    stealItem.enabled=capable&&!locked&&!journey&&(p=='H'||(p=='M'&&!walk.returning));
    if(p=='I' && phase!=p)report([NSString stringWithFormat:@"board carrying=%02x",cargo]);
    if(phase==p && trip==id)return;
    report([NSString stringWithFormat:@"trip=%08x phase=%c energy=%u",id,p,energy]);
    if(trip!=id){active=false;recall=false;[panel orderOut:nil];}
    if(p=='H'&&phase=='O')invitation=Walk::Aim::None;
    phase=p;trip=id;nextHome=0;
    if(p!='H')request=false;
    if(p=='H'){
        outings.home(now(),arc4random_uniform(1000000)/1000000.);
        report([NSString stringWithFormat:@"quiet at home for at least %.0f seconds",outings.allowAt-now()]);
    }
    if(glassOnConnect && p=='H'){glassOnConnect=false;pendingScene=1;[self send:'V'];}
    if(visitOnConnect && !locked && p=='H'){visitOnConnect=false;request=true;nextTx=0;}
    if(p=='M'||p=='C'){
        if(!active){
            using Aim=Walk::Aim;
            int hour=int([NSCalendar.currentCalendar component:NSCalendarUnitHour fromDate:NSDate.date]);
            Outings::Context context{extended,presence==breach::Presence::Working,
                hour==12||hour==13||hour>=18||hour<7,extended&&follow&&now()>=nextWave,extended&&shelf!=0};
            if(!extended||(invitation==Aim::Gift&&!shelf)||(invitation==Aim::Wave&&!follow))invitation=Aim::None;
            // A cross-screen game must not draw or advance the normal outing history.
            auto aim=journey?Aim::Play:outings.pick(arc4random_uniform(1000000)/1000000.,energy,capable&&collect,forceCollect,traits,context,invitation);
            invitation=Aim::None;
            if(colourVisit){if(!journey)aim=Aim::Peek;colourVisit=false;}
            walk.begin(id,NSScreen.screens.firstObject.visibleFrame.size.width,energy,stride,clock,aim);
            walk.recognise(traits);
            walk.bias=int(std::min(bias,8u));
            walk.pose.home.play.saved.costume=hat%4;
            if(journey){
                walk.startGame(breach::Trip(journey));
                report([NSString stringWithFormat:@"play27 start=%s stage=%u",walk.name(),stage]);
            }
            if(aim==Aim::Gift)walk.bring(shelf,traits,roomTone);
            if(aim==Aim::Wave)nextWave=now()+900;
            report([NSString stringWithFormat:@"outing=%@ limit=%.1f",@[@"探头",@"探窗",@"闲逛",@"玩耍",@"收藏",@"陪伴",@"躲猫猫",@"午睡",@"挥手",@"展示收藏"][int(aim)],walk.deadline]);
            if(aim==Aim::Gift)report([NSString stringWithFormat:@"borrowed=%02x shelf=%08x",walk.souvenir,shelf]);
            active=true;announced=pendingPlan=false;refreshAt=0;
            [self seeWallpaper];
            if(aim==Walk::Aim::Collect && p=='M'){[self scan];[self planTrip:forceCollect];}
            forceCollect=false;
        }
        if(p=='C')recall=true;
        status.title=p=='C'?@"正在回家":@[@"正在 Mac 散步",@"正在追球",@"正在搬箱子",@"正在画画"][journey];
        action.title=@"叫它回家";action.enabled=p=='M';
    }else{
        [toys orderOut:nil];[panel orderOut:nil];active=false;recall=false;
        if(p!='H')status.title=p=='O'?@"正在钻过裂缝":@"正在回到小屋";
        action.title=@"现在出门";action.enabled=atHome;
    }
}
-(void)tick:(NSTimer*)t {
    (void)t;
    double at=now(),dt=at-lastTick;lastTick=at;
    if(suspended)return;
    if(fd<0){
        if(at<retry)return;
        retry=at+1;
        fd=connectPort();
        if(fd<0){
            status.title=boardSerial()?@"等待设备":@"请配置 USB 序列号 · BoardSerial";
            return;
        }
        report(@"USB opened");
        lastRx=at;nextTx=0;
    }
    if(at-lastRx>(phase?1.25:5)){[self disconnect];return;}
    char buf[2048];
    ssize_t n=read(fd,buf,sizeof(buf));
    if(n<0 && errno!=EAGAIN && errno!=EINTR){[self disconnect];return;}
    for(int i=0;i<n;++i){
        if(buf[i]=='\n'){
            [self parse:line.c_str()];line.clear();
        }else if(buf[i]!='\r' && line.size()<512)line.push_back(buf[i]);
    }
    if(active && !walk.finished){
        NSScreen* screen=NSScreen.screens.firstObject;
        if(!screen){[self disconnect];return;}
        sampleWorld(walk.world,screen,at>=refreshAt,follow);
        if(pendingPlan && (!scanBusy||walk.elapsed>=7))[self planTrip:pendingEarly];
        if(at>=refreshAt)refreshAt=at+(walk.onWall()?.05:.20);
        auto before=walk.mode;
        auto evidence=walk.evidence;
        walk.tick(dt,recall);
        if(modern && !walk.trained && walk.mode==Walk::M::Nuzzle && (walk.evidence&breach::Memory::Nuzzle) &&
           (walk.x<walk.world.width*.25||walk.x>walk.world.width*.75)){
            [self send:'K'];walk.trained=true;
        }
        if(journey&&!locked&&!walk.returning&&!walk.finished){
            [toys setFrameOrigin:screen.visibleFrame.origin];
            [toyView show:walk];
            if(!toys.visible){[toys orderFrontRegardless];report(@"play27 overlay visible");}
        }else if(toys.visible){
            [toys orderOut:nil];
            report([NSString stringWithFormat:@"play27 overlay closed carried=%d",int(walk.carrying)]);
        }
        if(evidence!=walk.evidence)nextWave=at+600;
        if(before!=walk.mode){
            report([NSString stringWithFormat:@"motion=%s ledges=%zu",walk.name(),walk.world.windows.size()]);
            switch(walk.mode){
                case Walk::M::Hide:status.title=@"藏在窗边偷看";break;
                case Walk::M::Corner:case Walk::M::Snooze:status.title=@"在桌角打盹";break;
                case Walk::M::Wave:case Walk::M::Approach:status.title=@"过来打个招呼";break;
                case Walk::M::Offer:status.title=[@"给你看" stringByAppendingString:propName(walk.souvenir)];break;
                case Walk::M::Seek:status.title=@"盯上了桌面图标";break;
                case Walk::M::Lift:status.title=[@"抱起了" stringByAppendingString:propName(walk.prize)];break;
                case Walk::M::Run: case Walk::M::Climb:status.title=@"正在爬窗";break;
                case Walk::M::Vault:case Walk::M::Perch:status.title=@"在窗顶上";break;
                case Walk::M::Chase:status.title=@"正在追鼠标";break;
                case Walk::M::Flinch:status.title=@"吓了一跳";break;
                case Walk::M::Nuzzle:status.title=@"蹭蹭指针";break;
                case Walk::M::Watch:status.title=@"探头张望";break;
                case Walk::M::Hunt:status.title=@"在扑光点";break;
                default:status.title=walk.pose.loot.carry?[NSString stringWithFormat:@"抱着%@回家",propName(walk.prize)]:(walk.returning?@"正在回家":@"正在 Mac 散步");break;
            }
        }
        if(locked){[panel orderOut:nil];}
        else if(walk.finished){
            [panel orderOut:nil];nextTx=0;
            report(@"desktop exit complete; requesting home");
        }else{
            NSRect floor=screen.visibleFrame;
            double left=round(walk.x-halfPanel);
            [panel setFrameOrigin:NSMakePoint(floor.origin.x+left,floor.origin.y+round(walk.y)-halfPanel)];
            [view showWalk:walk clip:-left];
            if(!panel.visible)[panel orderFrontRegardless];
            if(!announced && walk.x>32){
                announced=true;
                // Check just this view's pixels, never the desktop behind it.
                NSBitmapImageRep *proof=[view bitmapImageRepForCachingDisplayInRect:view.bounds];
                [view cacheDisplayInRect:view.bounds toBitmapImageRep:proof];
                unsigned opaque=0,transparent=0,red=0;
                for(int y=0;y<proof.pixelsHigh;y+=2)for(int x=0;x<proof.pixelsWide;x+=2){
                    NSColor *pixel=[proof colorAtX:x y:y];
                    if(pixel.alphaComponent<.05)++transparent;
                    if(pixel.alphaComponent>.95){
                        ++opaque;
                        if(pixel.redComponent>.8 && pixel.greenComponent<.4)++red;
                    }
                }
                report([NSString stringWithFormat:@"view sampled opaque=%u transparent=%u red=%u onScreen=%d",
                        opaque,transparent,red,(panel.occlusionState&NSWindowOcclusionStateVisible)!=0]);
                report([NSString stringWithFormat:@"pet window=%ld visible=%d mouseThrough=%d rect=%@",
                  (long)panel.windowNumber,panel.visible,panel.ignoresMouseEvents,NSStringFromRect(panel.frame)]);
            }
        }
    }
    if(phase && at>=nextHome){if(modern)[self send:'U'];[self send:'E'];[self send:'W'];nextHome=at+2;}
    if(at>=nextTx){
        char cmd=outings.command(at,automatic,request,recall,active&&walk.finished);
        if(active&&phase=='M'&&walk.extended()&&!walk.returning&&walk.elapsed<5)[self send:'L'];
        if(restore && phase=='H')[self send:'S'];
        if(hasDiary && active && phase=='M' && walk.evidence)[self send:'B'];
        if(active&&walk.finished&&cmd=='D')[self send:'T'];
        [self send:cmd];nextTx=at+.20;
    }
}
@end

int main(int argc,char **argv){
    @autoreleasepool {
        if(argc>1 && !strcmp(argv[1],"--port")){
            NSString *path=boardPath();
            if(path)puts(path.UTF8String);
            return path?0:1;
        }
        NSApplication *app=NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
        if(argc>1 && !strcmp(argv[1],"--palette")){
            NSURL *url=[NSWorkspace.sharedWorkspace desktopImageURLForScreen:NSScreen.screens.firstObject];
            printf("wallpaper=%03x appIcon=%x type=%s\n",wallpaperTone(url),iconTone(NSBundle.mainBundle.bundleURL),url.pathExtension.UTF8String?:"unknown");
            return 0;
        }
        __attribute__((objc_precise_lifetime)) Bridge *bridge=[Bridge new];
        app.delegate=bridge;
        [app run];
    }
    return 0;
}
