#pragma once
#import <AppKit/AppKit.h>
#include "walk.h"

// Quartz window bounds start at the top-left of the primary screen.
// No window images, names or pointer histories are needed.
static void refreshLedges(World &world,NSScreen *screen){
    NSRect area=screen.visibleFrame;
    double baseline=NSMaxY(screen.frame)-NSMinY(area);
    NSArray *windows=CFBridgingRelease(CGWindowListCopyWindowInfo(
        kCGWindowListOptionOnScreenOnly|kCGWindowListExcludeDesktopElements,kCGNullWindowID));
    world.windows.clear();
    for(NSDictionary* window in windows){
        if([window[(id)kCGWindowLayer] intValue]!=0 ||
           [window[(id)kCGWindowOwnerPID] intValue]==getpid() ||
           [window[(id)kCGWindowAlpha] doubleValue]<.45) continue;
        CGRect r;
        if(!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)window[(id)kCGWindowBounds],&r))continue;
        double l=CGRectGetMinX(r)-NSMinX(area),right=l+r.size.width;
        double top=baseline-CGRectGetMinY(r),bottom=top-r.size.height;
        if(r.size.width<95||r.size.height<65||right<20||l>world.width-20||
           top<1||bottom>world.height-30)continue;
        world.windows.push_back({[window[(id)kCGWindowNumber] unsignedIntValue],l,bottom,right,top});
    }
}
static void sampleWorld(World& world,NSScreen* screen,bool refresh,bool follow){
    NSRect r=screen.visibleFrame;
    world.width=NSWidth(r);world.height=NSHeight(r);
    if(refresh)refreshLedges(world,screen);
    world.pointer=false;
    if(follow){
        NSPoint mouse=NSEvent.mouseLocation;
        // A pointer parked on the Dock or menu bar still attracts the pet.
        // Place the goal on the reachable side, leaving the whole sprite visible.
        world.pointer=NSPointInRect(mouse,screen.frame);
        world.mx=std::clamp(mouse.x-r.origin.x,29.,world.width-29.);
        world.my=std::clamp(mouse.y-r.origin.y,30.,world.height-92.);
    }
}
