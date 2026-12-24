#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>
#import <CoreGraphics/CoreGraphics.h>
#include <dlfcn.h>
#import <objc/runtime.h>
#include <unistd.h>
#include <signal.h>
#define show(fmt,...) do{fprintf(stderr,"%.3f " fmt "\n",NSDate.date.timeIntervalSince1970,##__VA_ARGS__);fflush(stderr);}while(0)
typedef CGDirectDisplayID ScreenID;
static inline void spin(double delay){
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:delay];
    while(end.timeIntervalSinceNow>0) @autoreleasepool {[[NSRunLoop mainRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:MIN(0.08,end.timeIntervalSinceNow)]];}
}
static ScreenID displays(BOOL unused){
    ScreenID ids[32], pad=0;
    uint32_t count=0;
    if (CGGetOnlineDisplayList(32,ids,&count)!=kCGErrorSuccess)return 0;
    for(unsigned i=0;i<count;i++){
        ScreenID d=ids[i];
        if(CGDisplayVendorNumber(d)==0x6161706c && CGDisplayModelNumber(d)==0x69506164) {
            if(pad) return 0;
            pad=d;
        }
    }
    return pad;
}
#import "Geometry.h"
static inline Geometry readGeometry(ScreenID d){
    CGDisplayModeRef m=d?CGDisplayCopyDisplayMode(d):NULL;
    if(!m)return (Geometry){0};
    Geometry g=geometry(CGDisplayModeGetWidth(m),CGDisplayModeGetHeight(m),
                        CGDisplayModeGetPixelWidth(m),CGDisplayModeGetPixelHeight(m));
    CGDisplayModeRelease(m);
    return g;
}
#include "Capabilities.h"
// A previous opt-in to the retired native option is not an opt-in to a
// virtual primary. Preserve existing virtual-primary choices across updates.
static inline BOOL primaryEnabled(NSUserDefaults *prefs){
    return [prefs boolForKey:@"SoloUSB"]&&[prefs boolForKey:@"SoloVirtual"];
}
static inline BOOL otherDesktopExcept(ScreenID padID,ScreenID sourceID){
    ScreenID ids[32];uint32_t count=0;
    // When display enumeration fails, do not attempt to create a bootstrap.
    if(CGGetOnlineDisplayList(32,ids,&count)!=kCGErrorSuccess)return YES;
    for(unsigned i=0;i<count;i++){
        ScreenID d=ids[i];if(d==padID||d==sourceID)continue;
        if(CGDisplayIsBuiltin(d)||!placeholderDisplay(CGDisplayVendorNumber(d),CGDisplayModelNumber(d)))return YES;
    }
    return NO;
}
static inline BOOL otherDesktop(ScreenID padID){return otherDesktopExcept(padID,0);}
static inline BOOL standardSource(ScreenID d){
    return d&&CGDisplayVendorNumber(d)==1439&&CGDisplayModelNumber(d)==120;
}
static inline BOOL soleDisplay(void){
    ScreenID d=displays(NO);
    ScreenID main=CGMainDisplayID();
    BOOL primaryBridge=main&&CGDisplayVendorNumber(main)==1439&&CGDisplayModelNumber(main)==602;
    BOOL promoted=standardSource(main)&&d&&CGDisplayMirrorsDisplay(d)==main&&!otherDesktopExcept(d,main);
    return d && (CGDisplayIsMain(d)||primaryBridge||promoted||!otherDesktop(d));
}
static inline BOOL unlockedConsole(void){
    NSDictionary *info=CFBridgingRelease(CGSessionCopyCurrentDictionary());
    return info && [info[(__bridge NSString *)kCGSessionOnConsoleKey] boolValue]
           && ![info[@"CGSSessionScreenIsLocked"] boolValue];
}
