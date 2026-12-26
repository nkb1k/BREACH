#pragma once
#import <CoreLocation/CoreLocation.h>
#import <AppKit/AppKit.h>
#include "home.h"

// Location stays on the Mac. Only a 0.1 degree grid point is used for forecasts.
struct Forecast {
    unsigned code=0;
    bool day=false;
    double observed=0,temperature=0;
    unsigned packet(double at)const{
        double left=observed+3600-at;
        if(!observed||left<1||left>3720)return 0;
        return breach::LocalTime::pack(code,day,unsigned(std::min(3600.,left)));
    }
    bool decode(NSData *body,double at){
        if(!body||body.length>65536)return false;
        id data=[NSJSONSerialization JSONObjectWithData:body options:0 error:nil];
        if(![data isKindOfClass:NSDictionary.class])return false;
        NSDictionary *current=data[@"current"];
        if(![current isKindOfClass:NSDictionary.class])return false;
        for(NSString *key in @[@"weather_code",@"is_day",@"time",@"temperature_2m"])
            if(![current[key] isKindOfClass:NSNumber.class]||!std::isfinite([current[key] doubleValue]))return false;
        double w=[current[@"weather_code"] doubleValue],d=[current[@"is_day"] doubleValue];
        double t=[current[@"temperature_2m"] doubleValue],stamp=[current[@"time"] doubleValue];
        if(w<0||w>99||w!=int(w)||breach::LocalTime::condition(unsigned(w))==255||
           (d!=0&&d!=1)||t< -100||t>70||stamp>at+120||at-stamp>=3600)return false;
        code=unsigned(w);day=d==1;observed=stamp;temperature=t;
        return true;
    }
};
struct FallbackLocation {
    double lat=0,lon=0;
    bool parse(NSDictionary *cfg){
        if(![cfg isKindOfClass:NSDictionary.class])return false;
        id y=cfg[@"Latitude"],x=cfg[@"Longitude"],name=cfg[@"Name"];
        if(![y isKindOfClass:NSNumber.class] || ![x isKindOfClass:NSNumber.class] ||
           ![name isKindOfClass:NSString.class] || ![name length])return false;
        double a=[y doubleValue],b=[x doubleValue];
        if(!std::isfinite(a)||!std::isfinite(b)||fabs(a)>90||fabs(b)>180)return false;
        lat=round(a*10)/10;lon=round(b*10)/10;
        return true;
    }
};
@interface WindowWeather : NSObject<CLLocationManagerDelegate>
-(void)install:(NSMenu*)menu live:(BOOL)enabled;
-(void)enable:(BOOL)enabled;
-(unsigned)packet;
-(void)refresh;
@end
@implementation WindowWeather {
    CLLocationManager *locator;
    NSMenuItem *statusLine,*followItem,*refreshItem;
    NSURLSessionDataTask *fetch;
    NSURLSession *session;
    NSTimer *timer;
    BOOL active,follow,asked,located;
    unsigned generation;
    double lat,lon;
    Forecast forecast;
    FallbackLocation fallback;
    NSString *summary,*city;
}
-(void)install:(NSMenu*)menu live:(BOOL)enabled {
    NSURL *file=[NSBundle.mainBundle URLForResource:@"WeatherFallback" withExtension:@"plist"];
    NSDictionary *config=file?[NSDictionary dictionaryWithContentsOfURL:file]:nil;
    if(fallback.parse(config))city=[config[@"Name"] copy];
    session=[NSURLSession sessionWithConfiguration:NSURLSessionConfiguration.ephemeralSessionConfiguration];
    statusLine=[menu addItemWithTitle:@"正在获取天气…" action:NULL keyEquivalent:@""];
    statusLine.enabled=NO;
    follow=![NSUserDefaults.standardUserDefaults boolForKey:@"fixedWeatherLocation"];
    followItem=[menu addItemWithTitle:(city?[@"跟随 Mac 定位 · 未定位时用" stringByAppendingString:city]:@"跟随 Mac 定位") action:@selector(toggle:) keyEquivalent:@""];
    followItem.target=self;followItem.state=follow?NSControlStateValueOn:NSControlStateValueOff;
    refreshItem=[menu addItemWithTitle:@"立即刷新天气" action:@selector(refresh) keyEquivalent:@""];
    refreshItem.target=self;
    [menu addItemWithTitle:@"天气数据 · Open-Meteo" action:@selector(source) keyEquivalent:@""].target=self;
    [self enable:enabled];
}
-(void)source { [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:@"https://open-meteo.com/"]]; }
-(void)toggle:(NSMenuItem*)sender {
    follow=!follow;
    [NSUserDefaults.standardUserDefaults setBool:!follow forKey:@"fixedWeatherLocation"];
    sender.state=follow?NSControlStateValueOn:NSControlStateValueOff;
    [self enable:active];
}
-(void)enable:(BOOL)enabled {
    active=enabled;followItem.enabled=refreshItem.enabled=enabled;
    ++generation;[fetch cancel];fetch=nil;[timer invalidate];timer=nil;
    locator.delegate=nil;[locator stopUpdatingLocation];locator=nil;
    forecast={};summary=nil;located=NO;lat=fallback.lat;lon=fallback.lon;
    if(!enabled){statusLine.title=@"实况已暂停 · 手动天气";return;}
    statusLine.title=@"正在获取天气…";
    if(follow){
        locator=[CLLocationManager new];
        locator.desiredAccuracy=kCLLocationAccuracyKilometer;
        locator.delegate=self;
    }
    [self refresh];
}
-(void)schedule:(double)seconds {
    [timer invalidate];
    __weak WindowWeather *weak=self;
    timer=[NSTimer timerWithTimeInterval:seconds repeats:NO block:^(NSTimer *){[weak refresh];}];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
}
-(unsigned)packet {
    if(!active)return 0;
    unsigned value=forecast.packet(NSDate.date.timeIntervalSince1970);
    if(!value&&forecast.observed)statusLine.title=@"天气已过期 · 正在重试";
    return value;
}
-(void)load {
    [fetch cancel];fetch=nil;
    unsigned request=++generation;
    if(!located&&!city){
        statusLine.title=follow?@"等待 Mac 定位 · 可改用手动晴雨":@"未配置备用城市 · 可改用手动晴雨";
        [self schedule:180];return;
    }
    NSString *url=[NSString stringWithFormat:@"https://api.open-meteo.com/v1/forecast?latitude=%.1f&longitude=%.1f&current=temperature_2m,weather_code,is_day&timeformat=unixtime",lat,lon];
    NSURLRequest *query=[NSURLRequest requestWithURL:[NSURL URLWithString:url] cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:14];
    fetch=[session dataTaskWithRequest:query completionHandler:^(NSData *bytes,NSURLResponse *response,NSError *error){
        dispatch_async(dispatch_get_main_queue(),^{
            if(request!=self->generation||!self->active)return;
            self->fetch=nil;
            if(error||[(NSHTTPURLResponse*)response statusCode]!=200||![self parse:bytes]){
                self->statusLine.title=[self packet]?[self->summary stringByAppendingString:@" · 缓存"]:@"天气暂不可用 · 3 分钟后重试";
                report(@"weather unavailable, retry scheduled");
                [self schedule:180];return;
            }
            [self schedule:900];
        });
    }];
    [fetch resume];
}
-(BOOL)parse:(NSData*)bytes {
    if(!forecast.decode(bytes,NSDate.date.timeIntervalSince1970))return NO;
    NSArray *names=@[@"晴",@"多云",@"阴",@"雾",@"雨",@"雪",@"雷雨"];
    NSString *place=located?@"当前位置":city;
    NSDateFormatter *fmt=[NSDateFormatter new];fmt.dateFormat=@"HH:mm";
    NSString *time=[fmt stringFromDate:[NSDate dateWithTimeIntervalSince1970:forecast.observed]];
    summary=[NSString stringWithFormat:@"%@ · %@  %.1f°C · %@",place,names[breach::LocalTime::condition(forecast.code)],forecast.temperature,time];
    statusLine.title=summary;
    report([NSString stringWithFormat:@"weather ok wmo=%u day=%d source=%@",forecast.code,int(forecast.day),located?@"system":@"fallback"]);
    return YES;
}
-(void)refresh {
    if(!active)return;
    if(!fetch)[self load];
    if(!locator)return;
    if(locator.authorizationStatus==kCLAuthorizationStatusNotDetermined && !asked){
        asked=YES;[locator requestWhenInUseAuthorization];
    }else if(locator.authorizationStatus==kCLAuthorizationStatusAuthorized)[locator requestLocation];
}
-(void)locationManagerDidChangeAuthorization:(CLLocationManager*)manager {
    if(manager!=locator||!active)return;
    if(manager.authorizationStatus==kCLAuthorizationStatusAuthorized)[manager requestLocation];
    else if(located)[self enable:YES];
}
-(void)locationManager:(CLLocationManager*)manager didUpdateLocations:(NSArray<CLLocation*>*)points {
    CLLocation *point=points.lastObject;
    if(manager!=locator||!active||!point||point.horizontalAccuracy<0||point.horizontalAccuracy>25000||
        fabs(point.timestamp.timeIntervalSinceNow)>900||!CLLocationCoordinate2DIsValid(point.coordinate))return;
    double y=round(point.coordinate.latitude*10)/10,x=round(point.coordinate.longitude*10)/10;
    if(located&&y==lat&&x==lon)return;
    lat=y;lon=x;located=YES;forecast={};summary=nil;
    statusLine.title=@"正在刷新当前位置天气…";[self load];
}
-(void)locationManager:(CLLocationManager*)manager didFailWithError:(NSError*)error {
    (void)error;
    if(manager!=locator||!active||!located)return;
    located=NO;lat=fallback.lat;lon=fallback.lon;forecast={};summary=nil;
    statusLine.title=@"定位暂不可用";[self load];
}
@end
