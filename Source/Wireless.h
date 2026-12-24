#pragma once
#import "WiFiTarget.h"
// Manual connection or a bounded same-iPad handoff can reuse a
// matching session if Control Center finished connecting in the meantime.
static int wirelessError(NSError *error){
    for(unsigned i=0;i<4&&[error isKindOfClass:NSError.class];i++){
        if([error.domain isEqualToString:@"SidecarErrorDomain"] && error.code==-455)return 45;
        error=error.userInfo[NSUnderlyingErrorKey];
    }
    return 48;
}
static int wifiSessionForTarget(NSString *key, BOOL disconnect, BOOL (^canProceed)(void),
                                ScreenID (^displayID)(void)){
    if(!key.length)return 46;
    if(!canProceed())return 35;
    id chosen=nil;
    for(unsigned i=0;i<24;i++){
        if(!canProceed())return 35;
        if(mgr.connectedDevices.count>1)return 49;
        id current=controlledPad();
        if(current){
            if(![identity(current) isEqualToString:key]||transport(current)!=1)return 49;
            if(!disconnect && displayID())return 0;
            chosen=current;
            break;
        }
        if(disconnect)return 0;
        chosen=oneMatching(mgr.devices,key);
        if(chosen)break;
        spin(.25);
    }
    if(!chosen)return 47;
    if(!canProceed())return 35;
    if(disconnect){
        if(![identity(controlledPad()) isEqualToString:key]||transport(controlledPad())!=1)return 49;
        if(!disconnectPad(chosen))return 36;
        for(int i=0;i<60 && (mgr.connectedDevices.count||displayID());i++)spin(.12);
        return !mgr.connectedDevices.count&&!displayID()?0:36;
    }
    if(!mgr.connectedDevices.count&&!displayID()){
        // No cable is attached. Use the native wireless configuration.
        // Do not negotiate USB-only settings or interrupt another session.
        __block BOOL answered=NO;
        __block NSError *failure=nil;
        [mgr connectToDevice:chosen withConfig:nil completion:^(NSError *e){
            dispatch_async(dispatch_get_main_queue(),^{failure=e;answered=YES;});
        }];
        for(int i=0;i<220&&!answered;i++){
            spin(.1);
            if(!canProceed())return 35;
            if(controlledPad()&&displayID())break;
        }
        if(!controlledPad()&&(!answered||failure))return wirelessError(failure);
    }
    for(unsigned i=0;i<80;i++){
        if(!canProceed())return 35;
        id dev=controlledPad();
        if(mgr.connectedDevices.count>1 || (dev&&![identity(dev) isEqualToString:key]))return 49;
        if(dev&&transport(dev)==1&&displayID()){
            spin(.45);
            if(!canProceed())return 35;
            return displayID()&&transport(controlledPad())==1&&[identity(controlledPad()) isEqualToString:key]?0:48;
        }
        if(dev&&transport(dev)==2)return 49;
        spin(.12);
    }
    return 48;
}
static int wirelessSession(BOOL disconnect,BOOL resume){
    if(!loadSidecarManager())return 30;
    NSUserDefaults *store=[[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
    NSString *selection=disconnect?nil:NSProcessInfo.processInfo.environment[wirelessSelection];
    NSString *key=selection?canonicalID(selection):preferredWiFi(store);
    if(resume&&(!selection||!key||![key isEqual:[store stringForKey:targetKey]]))return 35;
    spin(resume?.22:.65);
    if(disconnect&&[identity(controlledPad()) isEqual:[store stringForKey:targetKey]])key=identity(controlledPad());
    if(soleDisplay()||!otherDesktop(displays(NO)))return 37;
    int status=wifiSessionForTarget(key,disconnect,^BOOL{
        return !stopped()&&unlockedConsole()&&noUSBPad()&&!soleDisplay();
    },^ScreenID{return displays(NO);});
    if(!status&&selection&&key&&!resume){
        [store setObject:key forKey:wirelessPreference];[store synchronize];
    }
    return status;
}
