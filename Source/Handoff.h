#include "Unplug.h"
// Methods of PadSwitch. Never substitute a nearby iPad or the last Wi-Fi
// choice for the verified USB pairing when a cable is removed.
- (void)forgetChange {
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(restoreRoute) object:nil];
    [_repairControl closeFile];_repairControl=nil;_repair=nil;
    _route=(RouteChange){0};_lostAt=0;_waitingMirror=NO;
}
- (void)rememberTransport {
    [self observeWiredPad];
    if(_phase!=Live||_soloActive||_waitingMirror||_quitting||!displays(NO))return;
    NSString *key=activePadIdentifier();
    LinkType actual=[self panelTransport];
    if(!key||actual==LinkUnknown)return;
    _liveID=key;_liveLink=actual;
    ScreenID source=CGDisplayMirrorsDisplay(displays(NO));
    if(standardSource(source))_liveSource=source;
    if(_route.to==actual&&CGDisplayMirrorsDisplay(displays(NO)))_route=(RouteChange){0};
}
- (BOOL)canFollowCable {
    return _followCable&&_phase==Live&&!_soloActive&&!_quitting&&!_locked&&!_plan.asleep&&!_plan.paused&&
        [_liveID isEqual:canonicalID([NSUserDefaults.standardUserDefaults stringForKey:@"PairedSidecarID"])]&&
        !soleDisplay()&&unlockedConsole();
}
- (void)noteCable:(uint64_t)cable {
    BOOL eligible=[self canFollowCable]&&(cable||noUSBPad());
    RouteChange change=routeChange(_liveLink,_plan.cable!=0,cable!=0,eligible,NSProcessInfo.processInfo.systemUptime);
    if(_waitingMirror&&eligible&&_route.to&&((_plan.cable!=0)!=(cable!=0))){
        // Replugging during discovery supersedes the earlier target.
        [_repairControl closeFile];_repairControl=nil;_repair=nil;
        change=(RouteChange){_route.to,cable?LinkWired:LinkWireless,NSProcessInfo.processInfo.systemUptime,false};
    }
    _route=change;
}
- (void)routePreference:(id)sender {
    _followCable=!_followCable;
    [NSUserDefaults.standardUserDefaults setBool:!_followCable forKey:@"DisableCableHandoff"];
    if(_followCable)[self cancelUnplug];
    else [self observeWiredPad];
    if(!_followCable&&_waitingMirror)[self stopThen:Off];
    else if(!_followCable)_route=(RouteChange){0};
    [self drawState];
}
- (void)repairSession {
    _route.attempted=true;
    NSTask *job=[NSTask new];_repair=job;
    job.executableURL=[NSBundle.mainBundle.bundleURL URLByAppendingPathComponent:@"Contents/Helpers/PadDriver"];
    job.arguments=@[_route.to==LinkWired?@"resume-usb":@"resume-wifi"];
    NSMutableDictionary *env=NSProcessInfo.processInfo.environment.mutableCopy;
    env[wirelessSelection]=_liveID;job.environment=env;
    NSPipe *pipe=NSPipe.pipe;job.standardInput=pipe;_repairControl=pipe.fileHandleForWriting;
    job.standardOutput=job.standardError=NSFileHandle.fileHandleWithNullDevice;
    __weak PadSwitch *owner=self;
    job.terminationHandler=^(NSTask *ended){
        dispatch_async(dispatch_get_main_queue(),^{
            PadSwitch *app=owner;
            if(!app||app->_repair!=ended)return;
            app->_repair=nil;[app->_repairControl closeFile];app->_repairControl=nil;
            if(ended.terminationStatus&&ended.terminationStatus!=35&&!displays(NO)){
                [app failure:ended.terminationStatus];[app stopThen:Off];
            }
        });
    };
    if(![job launchAndReturnError:NULL]){[self failure:16];[self stopThen:Off];}
}
- (void)restoreRoute {
    if(!_waitingMirror||_phase!=Live)return;
    [self usbUpdated];
    double now=NSProcessInfo.processInfo.systemUptime;
    BOOL valid=[self canFollowCable]&&now-_lostAt<9.0;
    // The display notification can precede IOKit removal.
    if(!valid||_route.to||now-_lostAt>.75){
        ScreenID d=displays(NO);
        NSString *current=activePadIdentifier();
        uint64_t cable=soleUSBPad();
        BOOL stable=cable==_plan.cable&&(cable||noUSBPad());
        RouteAction action=routeAction(_route,now,valid&&stable,!!cable,[current isEqual:_liveID],
                                      current!=nil,d!=0,[self panelTransport]);
        if(action==RouteStop){
            if(valid&&_route.to&&!d)[self failure:49];
            lostConnection(&_plan);[self stopThen:Off];return;
        }
        if(action==RouteAttach){
            // The fresh mirror worker validates the exact source and rejects
            // foreign mirrors. macOS can already have restored the owned pair.
            if(soleDisplay()){[self stopThen:Off];return;}
            unsigned char packet[5]={'R'};memcpy(packet+1,&d,sizeof(d));
            if(![_control writeData:[NSData dataWithBytes:packet length:sizeof(packet)] error:nil]){
                [self stopThen:Off];return;
            }
            [self forgetChange];_phase=Starting;[self drawState];return;
        }
        if(action==RouteConnect)[self repairSession];
    }
    if(_waitingMirror)[self performSelector:@selector(restoreRoute) withObject:nil afterDelay:.18];
}
- (void)lostMirror {
    if(_phase!=Live||_quitting||_soloActive||_waitingMirror)return;
    [self cancelProbe];[self usbUpdated];
    [self prepareSoloFallback];
    if(_handoverCable){[self stopThen:Off];return;}
    _waitingMirror=YES;_lostAt=NSProcessInfo.processInfo.systemUptime;
    [self drawState];[self restoreRoute];
}
