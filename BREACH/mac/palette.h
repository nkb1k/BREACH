#pragma once
#import <AppKit/AppKit.h>
#import <ImageIO/ImageIO.h>
#include <algorithm>
#include <array>

// A thumbnail lives only for this calculation. Select a saturated colour
// cluster rather than averaging complementary colours into muddy grey.
static unsigned paletteOf(CGImageRef image){
    if(!image)return 0;
    uint8_t rgba[32*32*4]{};
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(rgba,32,32,8,32*4,cs,
        kCGImageAlphaPremultipliedLast|uint32_t(kCGBitmapByteOrder32Big));
    CGColorSpaceRelease(cs);
    if(!ctx)return 0;
    CGContextSetInterpolationQuality(ctx,kCGInterpolationMedium);
    CGContextDrawImage(ctx,CGRectMake(0,0,32,32),image);
    CGContextRelease(ctx);
    std::array<unsigned,8> weights{};
    int light=0,count=0;
    for(unsigned i=0;i<sizeof rgba;i+=4){
        if(rgba[i+3]<160)continue;
        int r=rgba[i],g=rgba[i+1],b=rgba[i+2];
        light+=(r*54+g*183+b*19)>>8;++count;
        int hi=std::max({r,g,b}),delta=hi-std::min({r,g,b});
        if(delta<14||hi<28)continue;
        int angle=hi==r?60*(g-b)/delta:hi==g?120+60*(b-r)/delta:240+60*(r-g)/delta;
        if(angle<0)angle+=360;
        int bucket=angle<19||angle>=349?1:angle<73?4:angle<157?2:angle<188?7:
                   angle<211?0:angle<252?6:angle<295?3:5;
        weights[bucket]+=unsigned(delta);
    }
    if(!count)return 0;
    auto best=std::max_element(weights.begin(),weights.end());
    // Muted scenes pick a cool grey-blue or pale honey textile.
    unsigned colour=*best?1+unsigned(best-weights.begin()):(light<135*count?7u:5u);
    return colour|(light<105*count?256u:0u);
}
static unsigned wallpaperTone(NSURL *url){
    // The default wallpaper may be an alias, directory or aerial provider.
    // Use the bundled still only for the default provider, never a screenshot.
    url=url.URLByResolvingSymlinksInPath;
    if(![url isFileURL]||url.hasDirectoryPath||[url.pathExtension.lowercaseString isEqual:@"mov"]){
        NSString *path=[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/com.apple.wallpaper/Store/Index.plist"];
        NSDictionary *settings=[NSDictionary dictionaryWithContentsOfURL:[NSURL fileURLWithPath:path] error:nil];
        NSArray *choices=settings[@"AllSpacesAndDisplays"][@"Linked"][@"Content"][@"Choices"];
        if(![choices.firstObject[@"Provider"] isEqual:@"default"])return 0;
        url=[NSURL fileURLWithPath:@"/System/Library/CoreServices/DefaultDesktop.heic"].URLByResolvingSymlinksInPath;
    }
    NSNumber *regular=nil;
    if(![url getResourceValue:&regular forKey:NSURLIsRegularFileKey error:nil]||!regular.boolValue)return 0;
    CGImageSourceRef src=CGImageSourceCreateWithURL((__bridge CFURLRef)url,nullptr);
    if(!src)return 0;
    NSDictionary *opts=@{(id)kCGImageSourceCreateThumbnailFromImageAlways:@YES,
                         (id)kCGImageSourceThumbnailMaxPixelSize:@80};
    CGImageRef thumbnail=CGImageSourceCreateThumbnailAtIndex(src,0,(__bridge CFDictionaryRef)opts);
    unsigned value=paletteOf(thumbnail);
    if(thumbnail)CGImageRelease(thumbnail);
    CFRelease(src);
    return value;
}
static unsigned iconTone(NSURL *url){
    NSImage *icon=[NSWorkspace.sharedWorkspace iconForFile:url.path];
    NSRect target=NSMakeRect(0,0,32,32);
    return paletteOf([icon CGImageForProposedRect:&target context:nil hints:nil])&15;
}
static NSString *toneName(unsigned value){
    return @[@"待发现",@"天蓝",@"珊瑚",@"薄荷",@"紫藤",@"蜂蜜",@"蔷薇",@"靛蓝",@"青绿"][std::min(8u,value&15)];
}
