#pragma once
#import <IOKit/IOKitLib.h>
#import <IOKit/serial/IOSerialKeys.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>

// An explicit preference takes precedence over a per-build local binding.
// Missing or malformed configuration must never select an arbitrary USB port.
static NSString *boardSerial(){
    id value=[NSUserDefaults.standardUserDefaults objectForKey:@"BoardSerial"]
        ?: [NSBundle.mainBundle objectForInfoDictionaryKey:@"BreachBoardSerial"];
    if(![value isKindOfClass:NSString.class])return nil;
    NSString *serial=value;
    if(serial.length!=17 || [serial rangeOfString:@"^([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}$"
        options:NSRegularExpressionSearch].location==NSNotFound)return nil;
    return serial.lowercaseString;
}
// Match the board's USB serial number even if macOS reassigns the callout path.
static NSString *boardPath(){
    NSString *wanted=boardSerial();
    if(!wanted)return nil;
    io_iterator_t iterator=0;
    if(IOServiceGetMatchingServices(kIOMainPortDefault, IOServiceMatching(kIOSerialBSDServiceValue), &iterator)!=KERN_SUCCESS)return nil;
    NSString *path=nil;
    while(io_object_t node=IOIteratorNext(iterator)){
        NSString *serial=CFBridgingRelease(IORegistryEntrySearchCFProperty(node,kIOServicePlane,
            CFSTR("USB Serial Number"),kCFAllocatorDefault,kIORegistryIterateRecursively|kIORegistryIterateParents));
        if([serial isKindOfClass:NSString.class] && [serial.lowercaseString isEqualToString:wanted]){
            path=CFBridgingRelease(IORegistryEntryCreateCFProperty(node,CFSTR(kIOCalloutDeviceKey),kCFAllocatorDefault,0));
        }
        IOObjectRelease(node);
        if(path)break;
    }
    IOObjectRelease(iterator);
    return [path hasPrefix:@"/dev/cu.usbmodem"]?path:nil;
}
static int connectPort(){
    NSString *path=boardPath();
    if(!path)return -1;
    int fd=open(path.fileSystemRepresentation,O_RDWR|O_NOCTTY|O_NONBLOCK|O_CLOEXEC);
    if(fd<0)return -1;
    termios settings{};
    if(tcgetattr(fd,&settings)<0||ioctl(fd,TIOCEXCL)<0){close(fd);return -1;}
    cfmakeraw(&settings);
    settings.c_cflag|=CLOCAL|CREAD;
    settings.c_cflag&=~(HUPCL|CRTSCTS);
    settings.c_cc[VMIN]=0;
    settings.c_cc[VTIME]=0;
    cfsetspeed(&settings,B115200);
    if(tcsetattr(fd,TCSANOW,&settings)<0){close(fd);return -1;}
    tcflush(fd,TCIFLUSH);
    return fd;
}
