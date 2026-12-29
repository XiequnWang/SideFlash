#define main originalSwitch
#include "Source/Switch.m"
#undef main
#import <assert.h>
@interface PrimaryExit : NSObject
@property int terminationStatus;
@end
@implementation PrimaryExit
@end
@interface UnplugProbe:PadSwitch
@property(copy) NSString *paired;
@property int closes,opens;
@property BOOL safe;
@end
@implementation UnplugProbe
- (NSString *)pairedPrimary {return self.paired;}
- (BOOL)canEndWiredSession {return self.safe;}
- (void)endWiredSession:(NSString *)key {assert([key isEqual:self.paired]);self.closes++;}
- (BOOL)wirelessReady {return YES;}
- (void)launch:(Mode)mode {assert(mode==ConnectWiFi);self.opens++;}
- (void)drawState {}
- (void)watchTransport {}
- (void)cancelProbe {}
- (void)run {
    self.paired=NSUUID.UUID.UUIDString;
    for(int i=0;i<15;i++){
        self.phase=i==1?Idle:Live;self.current=i==1?Off:Standard;
        _plan=(ConnectionPolicy){.cable=42,.enabled=i!=1,.asleep=i==5,.wakeWindow=i==6};
        _locked=i==7;_soloActive=i==8;_tryingPrimary=i==9;_followCable=i==2;self.safe=i!=10;
        self.closes=0;
        NSString *key=i==3?NSUUID.UUID.UUIDString:self.paired;
        [self recordWiredPad:key transport:i==4?LinkWireless:LinkWired cable:i==11?43:42];
        if(i==12)self.paired=NSUUID.UUID.UUIDString;
        if(i==13)[self recordWiredPad:key transport:LinkWireless cable:42];
        [self handleUnplug:i==14?43:0];
        [self handleUnplug:0];
        assert(self.closes==(i<2));
    }
    self.phase=Idle;self.current=Off;_plan.cable=0;
    NSMenuItem *wifi=NSMenuItem.new;wifi.representedObject=self.paired;
    [self connectWireless:wifi];
    [self handleUnplug:0];
    assert(self.opens==1&&!self.closes&&!_followCable);
    puts("PASS unplug opt-out, native and high refresh, quick replug, USB auto-connect independent, mismatch, sleep, solo and manual Wi-Fi");
    if(noUSBPad()){
        // Exercise the actual IOKit refresh path against an empty USB bus.
        // Never launch a driver or change a real Sidecar session.
        self.phase=Live;self.current=Standard;
        _plan=(ConnectionPolicy){.enabled=true,.cable=42};
        [self recordWiredPad:self.paired transport:LinkWired cable:42];
        [self usbUpdated];[self usbUpdated];
        assert(self.closes==1&&!_plan.cable&&!_plan.pending&&!_route.to);
        self.phase=Idle;self.current=Off;
        _unplug=NSTask.new;
        [self connectWireless:wifi];assert(self.opens==1);
        [self cancelUnplug];[self connectWireless:wifi];[self usbUpdated];
        assert(self.opens==2&&self.closes==1&&!_plan.paused&&!_followCable);
        puts("PASS repeated IOKit refresh consumes one unplug, blocks stale Wi-Fi clicks until completion and permits manual reconnect");
    }
}
@end
@interface Stub : PadSwitch
@property int calls;
@property Mode requestedMode;
@property BOOL reuse;
@end
@implementation Stub
- (void)checkUnlock:(uint64_t)cable {assert(cable);[self advanceAuto:PadUnlocked];}
- (void)launch:(Mode)mode { self.calls++;self.requestedMode=mode; }
- (BOOL)canReuseDesktop:(ScreenID)pad cable:(uint64_t)cable {return self.reuse&&pad==3&&cable==42;}
- (void)testReturn {
    for(int i=0;i<10;i++){
        self.reuse=i!=0;_keptPad=i==2?0:3;_keptCable=42;
        _plan=(ConnectionPolicy){.enabled=i!=3,.paused=i==4,.cable=i==5?43:42,.asleep=i==6,.pending=i==7};
        _locked=i==8;
        if(i==9)[self forgetPrimary];
        [self resumeDesktop];[self resumeDesktop];
        assert(self.calls==(i>=1?1:0));
        if(self.calls)assert(self.requestedMode==Standard);
    }
    puts("PASS one secondary mirror attempt on monitor return, cancelled on cable, pause, sleep, lock or mismatch");
}
- (void)testRelease:(int)rc kept:(BOOL)kept {
    _plan=(ConnectionPolicy){.enabled=true,.cable=42};
    _tryingPrimary=YES;_primaryKept=kept;_keptCable=42;_keptPad=3;
    self.reuse=YES;self.phase=Live;self.current=Standard;
    PrimaryExit *job=[PrimaryExit new];job.terminationStatus=rc;
    self.worker=(NSTask *)job;
    [self finished:self.worker];
    assert(self.phase==Idle&&!_tryingPrimary&&!self.calls&&!_plan.paused);
}
@end
int main(int argc, const char **argv){@autoreleasepool{
    [[UnplugProbe new] run];
    [[Stub new] testReturn];
    if(displays(NO)&&!soleDisplay()){
        Stub *released=[Stub new],*stopped=[Stub new],*cancelled=[Stub new];
        [released testRelease:38 kept:YES];
        [stopped testRelease:0 kept:YES];
        [cancelled testRelease:38 kept:NO];
        spin(1.2);
        assert(released.calls==1&&stopped.calls==1&&!cancelled.calls);
        assert(released.requestedMode==Standard&&stopped.requestedMode==Standard);
        puts("PASS helper-first and AppKit-first return to dual display, unconfirmed primary stays off");
    }
    ConnectionPolicy p={0};
    setAutomatic(&p,1);assert(!takeRequest(&p,0,0));
    changeCable(&p,3);assert(takeRequest(&p,0,0));assert(!takeRequest(&p,0,0));
    changeCable(&p,3);assert(!takeRequest(&p,0,0));
    lostConnection(&p);assert(p.paused);
    sleepNow(&p);wakeNow(&p,4);assert(!takeRequest(&p,0,0));
    changeCable(&p,5);assert(p.paused);
    p.wakeWindow=false;
    changeCable(&p,0);changeCable(&p,6);assert(takeRequest(&p,0,0));
    sleepNow(&p);lostConnection(&p);assert(!p.paused);
    wakeNow(&p,6);assert(!takeRequest(&p,1,0));assert(!takeRequest(&p,0,1));assert(takeRequest(&p,0,0));
    setAutomatic(&p,0);changeCable(&p,7);wakeNow(&p,7);assert(!takeRequest(&p,0,0));
    setAutomatic(&p,1);assert(takeRequest(&p,0,0));
    pauseConnection(&p);planStart(&p);assert(!takeRequest(&p,0,0));
    userConnect(&p);assert(!p.paused);
    puts("PASS cable / manual close / pause over sleep / replug / wake / lock / duplicate events / opt out / resume");
    if(argc!=2 || strcmp(argv[1],"--usb"))return 0;
    Stub *agent=[Stub new];
    [agent setupAuto];
    assert([agent valueForKey:@"watcher"] && soleUSBPad());
    if(soleDisplay()){
        [agent attemptAuto];assert(!agent.calls);
        puts("PASS existing sole display never reconnects during startup");
        return 0;
    }
    [agent attemptAuto];assert(agent.calls==1&&agent.requestedMode==Connect);
    [agent attemptAuto];assert(agent.calls==1);
    [agent nap:nil];[agent awake:nil];[agent locked:nil];[agent attemptAuto];assert(agent.calls==1);
    [agent unlocked:nil];[agent attemptAuto];assert(agent.calls==2);
    [agent deviceNotice];[agent usbUpdated];[agent attemptAuto];assert(agent.calls==2);
    puts("PASS installed live IOKit observers, startup, simulated workspace sleep/wake/lock/unlock and USB handler deduplication");
    if(displays(NO)&&!soleDisplay()){
        agent.phase=Live;agent.current=Standard;
        [agent turnOnHighRefresh:nil];assert(agent.calls==2);
        [agent turnOffHighRefresh:nil];assert(agent.phase==Stopping&&agent.queued==Off);
        assert(agent.calls==2);
        agent.phase=Idle;agent.current=Off;
        [agent turnOffHighRefresh:nil];assert(agent.calls==2);
        [agent turnOnHighRefresh:nil];
        assert(agent.calls==3&&agent.requestedMode==Standard);
        puts("PASS existing display goes directly to mirror, stale commands ignored and Off queues no reconnect");
    }
    return 0;
}}
