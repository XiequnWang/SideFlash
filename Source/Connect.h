#pragma once
#include "USB.h"
#include "ConnectionPolicy.h"

static int usbConnectionFailure(NSError *error){
    // Only retry a missing Sidecar target. A timeout, rejection or unrelated
    // domain with the same number must not trigger another connection.
    for(unsigned i=0;i<4&&[error isKindOfClass:NSError.class];i++){
        if([error.domain isEqualToString:@"SidecarErrorDomain"])
            return error.code==-200?USBTargetNotReady:34;
        error=error.userInfo[NSUnderlyingErrorKey];
    }
    return 34;
}

// Never pick an arbitrary nearby device. Pin the sole previously used iPad
// while it is cabled, then require that same Sidecar UUID on later attempts.
static NSString *targetKey=@"PairedSidecarID";
static NSString *identity(id d) {
    id key=property(d,@"identifier");
    return [key isKindOfClass:NSUUID.class]?[key UUIDString]:nil;
}
static id oneMatching(NSArray *devices, NSString *key){
    for(id dev in devices)if(key && [identity(dev) isEqualToString:key])return dev;
    return nil;
}
static BOOL loadSidecarManager(void){
    if(!dlopen("/System/Library/PrivateFrameworks/SidecarCore.framework/SidecarCore",RTLD_LAZY))return NO;
    mgr=[(Class<Man>)NSClassFromString(@"SidecarDisplayManager") sharedManager];
    if(!mgr || ![mgr respondsToSelector:@selector(devices)] ||
       ![mgr respondsToSelector:@selector(connectedDevices)] ||
       ![mgr respondsToSelector:@selector(configForDevice:)] ||
       ![mgr respondsToSelector:@selector(connectToDevice:withConfig:completion:)] ||
       ![mgr respondsToSelector:@selector(disconnectFromDevice:completion:)])return NO;
    return YES;
}
static int wireSession(BOOL disconnect, BOOL checkOnly,uint64_t requiredCable){
    if(!loadSidecarManager())return 30;
    NSUserDefaults *store=[[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
    NSString *key=[store stringForKey:targetKey];
    if(requiredCable&&!key.length)return 32;
    spin(.6);
    if(disconnect){
        if(!mgr.connectedDevices.count && !displays(NO))return 0;
        id dev=controlledPad();
        if(soleDisplay())return 37;
        if(!dev || ![identity(dev) isEqualToString:key] || transport(dev)!=2)return 32;
        if(stopped())return 35;
        if(!disconnectPad(dev))return 36;
        for(int i=0;i<60 && (mgr.connectedDevices.count || displays(NO));i++)spin(.12);
        return !mgr.connectedDevices.count && !displays(NO)?0:36;
    }
    uint64_t cable=soleUSBPad();
    if(!cable || (requiredCable && cable!=requiredCable))return 31;
    id chosen=nil;
    for(int i=0;i<48;i++){
        if(stopped())return 35;
        if(mgr.connectedDevices.count>1)return 32;
        NSArray *options=mgr.devices;
        id current=controlledPad();
        if(!key.length){
            id recent=[property(mgr,@"recentDevices") firstObject];
            id candidate=current?:((options.count==1)?options.firstObject:nil);
            if(candidate && [identity(candidate) isEqualToString:identity(recent)] && (!current||transport(current)==2))
                key=identity(candidate);
        }
        if(current&&key.length&&![identity(current) isEqualToString:key])return 32;
        chosen=oneMatching(current?@[current]:options,key);
        if(chosen)break;
        if(soleUSBPad()!=cable)return 31;
        spin(.25);
    }
    if(!chosen || !key.length)return mgr.devices.count?32:33;
    if(soleUSBPad()!=cable || stopped())return 35;
    if(checkOnly)return 0;
    if(requiredCable&&!unlockedConsole())return 35;
    if(!mgr.connectedDevices.count && !displays(NO)) {
        // Bring a new session up once without tearing down an existing one.
        id conf=makeConfig();
        if(!conf)return 30;
        __block BOOL answered=NO;
        __block int failure=34;
        // Cover the initial desktop attach too. This is best effort, with
        // a short expiry even if Sidecar times out. Never draw a black fade.
        CGDisplayFadeReservationToken token=kCGDisplayFadeReservationInvalidToken;
        if(unlockedConsole()&&independentMain(CGMainDisplayID()))
            CGAcquireDisplayFadeReservation(3.0,&token);
        @try{
            [mgr connectToDevice:chosen withConfig:conf completion:^(NSError *e){
                dispatch_async(dispatch_get_main_queue(),^{
                    answered=YES;failure=e?usbConnectionFailure(e):0;
                    if(e)show("USB connection returned %s %ld",e.domain.UTF8String,(long)e.code);
                });
            }];
            for(int i=0;i<200 && !answered;i++){
                spin(.1);
                if(stopped() || (i%5==4 && soleUSBPad()!=cable))return 35;
            }
        }@finally{
            if(token)CGReleaseDisplayFadeReservation(token);
        }
        if(failure&&!controlledPad())return failure;
    }
    // Wait for WindowServer to finish attaching. High refresh uses a fresh
    // process after this helper exits to avoid stale CG display snapshots.
    for(int i=0;i<80;i++){
        id dev=controlledPad();
        if(dev && ![identity(dev) isEqualToString:key])return 32;
        if(dev && transport(dev)==2 && displays(NO)){
            if(![store stringForKey:targetKey]){
                [store setObject:key forKey:targetKey];[store synchronize];
            }
            spin(.7);
            return stopped()?35:0;
        }
        if(dev && transport(dev)!=0 && transport(dev)!=2)return 32;
        if(stopped()||soleUSBPad()!=cable)return 35;
        spin(.15);
    }
    return 34;
}
