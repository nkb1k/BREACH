#pragma once
#import <AppKit/AppKit.h>
#include <arpa/inet.h>
#include <vector>
#include <algorithm>
#include "selection.h"
static NSString *propName(unsigned code){
    return @[@"空位",@"袖珍相框",@"场记板",@"档案盒",@"小书",@"蝴蝶结包裹",@"游戏手柄",@"黑胶唱片",@"星光瓶"][std::min(8u,code>>4)];
}
static unsigned kind(NSString *ext,BOOL folder){
    if([@[@"jpg",@"png",@"jpeg",@"heic",@"tif",@"webp",@"gif"] containsObject:ext])return 1;
    if([@[@"mp4",@"mov",@"mkv",@"m4v"] containsObject:ext])return 2;
    if([@[@"app",@"command",@"sh",@"py",@"cpp",@"swift"] containsObject:ext])return 6;
    if(folder)return 3;
    if([@[@"md",@"txt",@"pdf",@"rtf",@"doc",@"docx",@"pages"] containsObject:ext])return 4;
    if([@[@"zip",@"7z",@"rar",@"tar",@"gz",@"dmg"] containsObject:ext])return 5;
    if([@[@"wav",@"m4a",@"mp3",@"aiff",@"flac"] containsObject:ext])return 7;
    return 8;
}
// Only the type, a colour and an optional Finder layout hint survive this scan.
static std::vector<Find> deskItems(NSMutableArray<NSURL*> *urls){
    NSFileManager *fm=NSFileManager.defaultManager;
    NSURL *desk=[fm URLsForDirectory:NSDesktopDirectory inDomains:NSUserDomainMask].firstObject;
    NSArray<NSURL*> *items=[fm contentsOfDirectoryAtURL:desk includingPropertiesForKeys:@[NSURLIsDirectoryKey,NSURLIsSymbolicLinkKey] options:NSDirectoryEnumerationSkipsHiddenFiles error:nil];
    std::vector<Find> finds;
    if(!items.count)return finds;
    NSURL *meta=[desk URLByAppendingPathComponent:@".DS_Store"];
    NSNumber *bytes=nil,*regular=nil,*symlink=nil;
    [meta getResourceValue:&bytes forKey:NSURLFileSizeKey error:nil];
    [meta getResourceValue:&regular forKey:NSURLIsRegularFileKey error:nil];
    [meta getResourceValue:&symlink forKey:NSURLIsSymbolicLinkKey error:nil];
    NSData *layout=nil;
    if(regular.boolValue&&!symlink.boolValue&&bytes.unsignedLongLongValue<2000000)
        layout=[NSData dataWithContentsOfURL:meta options:NSDataReadingMappedIfSafe error:nil];
    unsigned ordinal=0;
    for(NSURL *url in items){
        if(++ordinal>400)break;
        NSNumber *folder=nil,*alias=nil;
        [url getResourceValue:&alias forKey:NSURLIsSymbolicLinkKey error:nil];
        if(alias.boolValue)continue;
        [url getResourceValue:&folder forKey:NSURLIsDirectoryKey error:nil];
        NSMutableData *key=[[url.lastPathComponent dataUsingEncoding:NSUTF16BigEndianStringEncoding] mutableCopy];
        [key appendBytes:"Ilocblob" length:8];
        int x=0,y=0;
        if(layout.length>key.length+12){
            auto r=[layout rangeOfData:key options:0 range:NSMakeRange(0,layout.length)];
            if(r.location!=NSNotFound && NSMaxRange(r)+12<=layout.length){
                uint32_t values[3];
                [layout getBytes:values range:NSMakeRange(NSMaxRange(r),12)];
                if(ntohl(values[0])>=8){
                    x=int(ntohl(values[1]));y=int(ntohl(values[2]));
                    if(x<1||x>16000||y<1||y>16000)x=y=0;
                }
            }
        }
        unsigned family=kind(url.pathExtension.lowercaseString,folder.boolValue);
        [urls addObject:url];
        finds.push_back({family*16+((x/10+y/20+ordinal)%16),x,y});
    }
    return finds;
}
