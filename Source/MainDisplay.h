#pragma once
#import <ColorSync/ColorSync.h>

// Read the actual primary, never NSScreen.mainScreen (which follows focus).
// Keep just one in-memory before/after pair for a Sidecar transition.
typedef struct {
    CFDictionaryRef (*info)(ScreenID);
    Boolean (*capable)(ScreenID);
    Boolean (*enabled)(ScreenID);
    void (*set)(ScreenID,Boolean);
} DisplayFunctions;
static DisplayFunctions displayFunctions(void){
    static DisplayFunctions api;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        void *h=dlopen("/System/Library/Frameworks/CoreDisplay.framework/CoreDisplay",RTLD_LAZY|RTLD_LOCAL);
        if(!h)return;
        api.info=dlsym(h,"CoreDisplay_DisplayCreateInfoDictionary");
        api.capable=dlsym(h,"CoreDisplay_Display_SupportsHDRMode");
        api.enabled=dlsym(h,"CoreDisplay_Display_IsHDRModeEnabled");
        api.set=dlsym(h,"CoreDisplay_Display_SetHDRModeEnabled");
    });
    return api;
}
static BOOL independentMain(ScreenID d){
    if(!d||d!=CGMainDisplayID()||!CGDisplayIsOnline(d)||!CGDisplayIsActive(d)||
       CGDisplayIsAsleep(d)||CGDisplayIsInMirrorSet(d)||CGDisplayMirrorsDisplay(d))return NO;
    uint32_t v=CGDisplayVendorNumber(d),m=CGDisplayModelNumber(d);
    if(placeholderDisplay(v,m)||v==0x6161706c||(v==1439&&(m==120||m==601||m==602)))return NO;
    if(CGDisplayIsBuiltin(d))return YES;
    DisplayFunctions f=displayFunctions();
    if(!f.info)return NO;
    NSDictionary *info=CFBridgingRelease(f.info(d));
    return [info[@"kCGDisplayIsVirtualDevice"] isEqual:@NO] && ![info[@"kCGDisplayIsAirPlay"] boolValue];
}
static NSArray *modeValues(CGDisplayModeRef m){
    if(!m)return nil;
    // Compare logical size, backing pixels and precise rate, not a mode number
    // that WindowServer may reassign when a display is attached.
    return @[@(CGDisplayModeGetWidth(m)),@(CGDisplayModeGetHeight(m)),
             @(CGDisplayModeGetPixelWidth(m)),@(CGDisplayModeGetPixelHeight(m)),
             @(CGDisplayModeGetRefreshRate(m))];
}
typedef NS_OPTIONS(NSUInteger, DisplayFix) {
    FixNone=0, FixMode=1, FixHDR=2, FixProfile=4
};
@interface MainDisplayState : NSObject
@property ScreenID screen;
@property(copy) NSString *uuid;
@property(copy) NSSet *otherScreens,*sidecar;
@property(copy) NSArray *mode;
@property uint32_t modeID,flags;
@property(strong) NSNumber *hdr;
@property(copy) NSString *profileID;
@property(copy) NSURL *factory,*custom;
+ (instancetype)read;
- (BOOL)sameMonitor:(MainDisplayState *)s;
- (DisplayFix)changesFrom:(MainDisplayState *)before;
- (BOOL)restore:(DisplayFix)fix;
@end
@implementation MainDisplayState
+ (instancetype)read {
    ScreenID d=CGMainDisplayID();
    if(!independentMain(d)||!unlockedConsole()||soleDisplay())return nil;
    CFUUIDRef uuid=CGDisplayCreateUUIDFromDisplayID(d);
    if(!uuid)return nil;
    MainDisplayState *s=[self new];s.screen=d;
    s.uuid=CFBridgingRelease(CFUUIDCreateString(NULL,uuid));
    NSDictionary *info=CFBridgingRelease(ColorSyncDeviceCopyDeviceInfo(kColorSyncDisplayDeviceClass,uuid));
    CFRelease(uuid);
    NSDictionary *factory=info[(__bridge id)kColorSyncFactoryProfiles],*custom=info[(__bridge id)kColorSyncCustomProfiles];
    NSString *key=factory[(__bridge id)kColorSyncDeviceDefaultProfileID];
    if([key isKindOfClass:NSString.class]){
        NSURL *base=factory[key][(__bridge id)kColorSyncDeviceProfileURL],*chosen=custom[key];
        if([base isKindOfClass:NSURL.class]&&base.fileURL&&
           (!chosen||([chosen isKindOfClass:NSURL.class]&&chosen.fileURL))){
            s.profileID=key;s.factory=base;s.custom=chosen;
        }
    }
    CGDisplayModeRef m=CGDisplayCopyDisplayMode(d);
    if(!m)return nil;
    s.mode=modeValues(m);s.modeID=CGDisplayModeGetIODisplayModeID(m);s.flags=CGDisplayModeGetIOFlags(m);
    CGDisplayModeRelease(m);
    DisplayFunctions f=displayFunctions();
    if(f.capable&&f.enabled&&f.capable(d))s.hdr=@(!!f.enabled(d));
    ScreenID ids[32];uint32_t count=0;
    if(CGGetOnlineDisplayList(32,ids,&count)||count>=32)return nil;
    NSMutableSet *others=[NSMutableSet set],*link=[NSMutableSet set];
    BOOL found=NO;
    for(unsigned i=0;i<count;i++){
        ScreenID n=ids[i];
        if(d==n){found=YES;continue;}
        uint32_t v=CGDisplayVendorNumber(n),model=CGDisplayModelNumber(n);
        if((v==0x6161706c&&model==0x69506164)||(v==1439&&model==120)){
            [link addObject:@[@(n),@(CGDisplayMirrorsDisplay(n))]];
        }else [others addObject:@[@(n),@(v),@(model),@(CGDisplayMirrorsDisplay(n))]];
    }
    s.otherScreens=others;s.sidecar=link;
    return found&&d==CGMainDisplayID()?s:nil;
}
- (BOOL)sameMonitor:(MainDisplayState *)s {
    return _screen&&_screen==s.screen&&[_uuid isEqual:s.uuid]&&[_otherScreens isEqual:s.otherScreens];
}
- (DisplayFix)changesFrom:(MainDisplayState *)before {
    DisplayFix changes=FixNone;
    if(![_mode isEqual:before.mode])changes|=FixMode;
    if(_hdr&&before.hdr&&![_hdr isEqual:before.hdr])changes|=FixHDR;
    // The rendered ICC data can change with HDR. Compare the selected profile
    // only within the same factory slot. nil is the factory selection.
    if([_profileID isEqual:before.profileID]&&[_factory isEqual:before.factory]&&
       !(_custom==before.custom||[_custom isEqual:before.custom]))changes|=FixProfile;
    return changes;
}
- (BOOL)restore:(DisplayFix)fix {
    MainDisplayState *current=MainDisplayState.read;
    if(![self sameMonitor:current]||!([current changesFrom:self]&fix))return NO;
    if(fix==FixMode){
        if([_mode.lastObject doubleValue]<=0)return NO; // variable or unknown
        NSDictionary *options=@{(__bridge id)kCGDisplayShowDuplicateLowResolutionModes:@YES};
        NSArray *modes=CFBridgingRelease(CGDisplayCopyAllDisplayModes(_screen,(__bridge CFDictionaryRef)options));
        for(id item in modes){
            CGDisplayModeRef m=(__bridge CGDisplayModeRef)item;
            if(CGDisplayModeGetIODisplayModeID(m)!=_modeID||CGDisplayModeGetIOFlags(m)!=_flags||
               ![modeValues(m) isEqual:_mode]||!CGDisplayModeIsUsableForDesktopGUI(m))continue;
            return CGDisplaySetDisplayMode(_screen,m,NULL)==kCGErrorSuccess;
        }
    }else if(fix==FixHDR){
        // Keep the private setter out of the UI process. The helper checks
        // the display identity again. Success requires a later readback.
        NSTask *helper=NSTask.new;
        helper.executableURL=[NSBundle.mainBundle.bundleURL URLByAppendingPathComponent:@"Contents/Helpers/PadDriver"];
        helper.arguments=@[@"restore-hdr",@(_screen).stringValue,_uuid,_hdr.boolValue?@"1":@"0"];
        helper.standardError=NSFileHandle.fileHandleWithNullDevice;
        return [helper launchAndReturnError:NULL];
    }else if(fix==FixProfile&&_profileID){
        NSURL *file=_custom?:_factory;
        if(!file.fileURL||![NSFileManager.defaultManager isReadableFileAtPath:file.path])return NO;
        CFUUIDRef uuid=CGDisplayCreateUUIDFromDisplayID(_screen);
        if(!uuid)return NO;
        NSString *key=CFBridgingRelease(CFUUIDCreateString(NULL,uuid));
        NSDictionary *values=@{_profileID:_custom?:(id)NSNull.null};
        BOOL ok=[key isEqual:_uuid]&&ColorSyncDeviceSetCustomProfiles(kColorSyncDisplayDeviceClass,uuid,(__bridge CFDictionaryRef)values);
        CFRelease(uuid);
        return ok;
    }
    return NO;
}
@end

// A fresh desktop connection can pass through a native Sidecar preset with
// different HDR, even when the final mirror already matches the main screen.
// Authorize a single correction only for that exact intermediate state.
static NSString *const nativeHDRKey=@"SideFlashNativeHDR";
static inline NSString *nativeStamp(MainDisplayState *state,ScreenID tablet){
    if(!state.uuid.length||!state.hdr||!tablet||state.otherScreens.count||
       state.sidecar.count!=1||![state.sidecar containsObject:@[@(tablet),@0]])return nil;
    return [NSString stringWithFormat:@"%@/%u/%u/%@/%@",state.uuid,state.screen,tablet,
            [state.mode componentsJoinedByString:@","],state.hdr];
}
static inline NSString *nativeCorrection(MainDisplayState *before,MainDisplayState *now,ScreenID tablet){
    if(!before||before.sidecar.count||![before sameMonitor:now]||
       [now changesFrom:before]!=FixHDR)return nil;
    return nativeStamp(now,tablet);
}

// A mode change can also fix HDR. HDR can in turn change the active profile.
// Re-read between steps. Never retry a rejected or ineffective change.
static inline DisplayFix nextDisplayFix(DisplayFix changes,DisplayFix tried){
    DisplayFix first=(changes&FixMode)?FixMode:(changes&FixHDR)?FixHDR:changes&FixProfile;
    return (first&tried)?FixNone:first;
}
