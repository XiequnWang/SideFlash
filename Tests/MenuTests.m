#define main originalSwitch
#include "Source/Switch.m"
#undef main
#include <assert.h>

// Keep the main thread in the same mode as an open NSMenu. No USB changes,
// real menu clicks, connection requests or display reconfiguration.
@interface MenuTimingProbe:PadSwitch
@property int detected,attempts,completed;
@end
@implementation MenuTimingProbe
- (void)launch:(Mode)mode {abort();}
- (void)launch:(Mode)mode continuing:(BOOL)flag {abort();}
- (void)refreshTools {}
- (BOOL)hasFastMirror {return self.phase==Live;}
- (PanelSupport)panelSupport {return PanelProMotion;}
- (NSString *)pairedPrimary {return @"11111111-1111-1111-1111-111111111111";}
- (void)usbUpdated {
    self.detected++;
    changeCable(&_plan,42);
    assert(_plan.pending);
    [self scheduleAuto:[self usbJoinDelay]];
}
- (void)attemptAuto {
    if(!takeRequest(&_plan,_locked,self.phase!=Idle))return;
    self.attempts++;self.phase=Starting;self.current=Connect;
    [self drawState];
    assert(![_trackingConnection isEnabled]);
    assert([_trackingConnection.title isEqual:[self text]]);
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        [self workerExited:NSTask.new];
    });
}
- (void)finished:(NSTask *)job {
    self.completed++;self.phase=Live;self.current=Standard;
    [self drawState];
}
- (void)run {
    NSMenuItem *button=[[NSMenuItem alloc] initWithTitle:@"USB" action:@selector(connectUSB:) keyEquivalent:@""];
    button.representedObject=@42;_trackingConnection=button;
    _plan.enabled=true;
    [self deviceNotice];[self deviceNotice];
    double start=CACurrentMediaTime();
    while(!self.completed&&CACurrentMediaTime()-start<4)
        [NSRunLoop.mainRunLoop runMode:NSEventTrackingRunLoopMode beforeDate:[NSDate dateWithTimeIntervalSinceNow:.05]];
    assert(self.detected==1&&self.attempts==1&&self.completed==1);
    assert(!button.enabled&&[button.title isEqual:[self text]]);
    [self connectUSB:button];spin(.12);
    assert(self.phase==Live&&self.attempts==1&&self.completed==1);
    _trackingConnection=nil;
    _plan.pending=true;
    [self scheduleAuto:.02];pauseConnection(&_plan);[self scheduleAuto:0];
    spin(.08);
    assert(self.attempts==1&&!_plan.pending);
    puts("PASS USB debounce, auto-connect, worker completion and inert menu row while tracking, no duplicate after dismissal");
}
@end

@interface MenuProbe : PadSwitch
@property NSInteger menuCount;
@property NSArray *lastTitles;
@property BOOL still;
@property BOOL native;
@end
@implementation MenuProbe
- (BOOL)reduceMotion {return self.still;}
- (BOOL)nativeDesktop {return self.native;}
- (PanelSupport)panelSupport {return PanelProMotion;}
- (BOOL)hasFastMirror {return self.phase==Live&&!_waitingMirror;}
- (NSString *)preferredWirelessID {return @"11111111-1111-1111-1111-111111111111";}
- (NSDictionary *)wirelessChoices {return @{[self preferredWirelessID]:@"Studio iPad"};}
- (void)setupAuto { _plan.enabled=YES; _plan.cable=1; [self drawState]; }
- (void)launch:(Mode)mode { assert(!"Unexpected launch"); }
- (void)stopThen:(Mode)mode {assert(!"Unexpected stop");}
- (void)toggle:(id)sender {assert(!"Unexpected toggle");}
- (void)menu {
    _menuCount++;
    NSMenu *m=[self makeMenu];
    _lastTitles=[m.itemArray valueForKey:@"title"];
    BOOL active=self.phase==Live;
    BOOL wifi=!_plan.cable&&!displays(NO)&&self.phase==Idle;
    BOOL usb=_plan.cable&&!displays(NO)&&self.phase==Idle;
    BOOL waiting=usb&&[self waitingForPad];
    NSMenuItem *power=[m itemWithTitle:active?@"关闭高刷":wifi?@"连接 iPad · Wi-Fi":waiting?@"解锁 iPad 后自动连接":usb?@"连接 iPad · USB":@"开启高刷"];
    assert(power && power.image);
    assert(![m itemWithTitle:active?@"开启高刷":@"关闭高刷"]);
    assert(![m itemWithTitle:@"标准高刷"]&&![m itemWithTitle:@"请求 120 FPS"]);
    assert(sel_isEqual(power.action,active?@selector(turnOffHighRefresh:):wifi?@selector(connectWireless:):usb?@selector(connectUSB:):@selector(turnOnHighRefresh:)));
    assert(power.enabled==((active||self.phase==Idle)&&!soleDisplay()&&!waiting));
    if(displays(NO))assert([m itemWithTitle:_plan.enabled?@"断开并暂停":@"断开随航"]!=nil);
    assert(([m itemWithTitle:@"关闭高刷"]!=nil)==(self.phase==Live));
    assert([[m itemWithTitle:@"退出"].keyEquivalent isEqual:@"q"]);
    assert(power.toolTip.length>0);
    if(self.phase==Live && displays(NO)){
        assert(m.numberOfItems==8 && [m itemWithTitle:@"设置…"]);
        for(NSMenuItem *item in m.itemArray)assert(item.separatorItem||item.action);
    }
    assert([m itemWithTitle:_plan.enabled&&_plan.paused?@"USB 自动连接 · 已暂停":@"USB 自动连接"]!=nil);
    assert([m itemWithTitle:@"自动切换 USB 和 Wi-Fi"]!=nil);
    assert([m itemWithTitle:@"设置…"]!=nil);
    if(usb)assert(m.itemArray.firstObject==power&&[power.representedObject unsignedLongLongValue]==_plan.cable);
}
- (void)testState:(StatusGlyph)glyph {
    _plan.enabled=YES; _plan.paused=NO;_plan.cable=1;_plan.pending=false;
    self.issue=nil;self.current=Off;self.phase=Idle;
    self.native=NO;_unlockWaits=0;
    switch(glyph){
    case GlyphStandard:self.current=Standard; self.phase=Live; break;
    case GlyphOff:_plan.paused=YES;break;
    case GlyphNative:self.native=YES;break;
    case GlyphLocked:_plan.pending=true;_unlockWaits=1;break;
    case GlyphError:self.issue=@"异常";break;
    case GlyphBusy:self.phase=Starting;self.current=Connect;break;
    default:abort();
    }
    [self drawState];
    NSStatusBarButton *b=self.item.button;
    NSImage *expected=glyph==GlyphBusy?statusImage(GlyphBusy,0):statusIcon(glyph);
    assert(b.title.length==0 && b.imagePosition==NSImageOnly && b.image==expected && b.image.isTemplate);
    assert([b.toolTip containsString:[self text]] && b.accessibilityLabel.length>0);
    assert(NSEqualSizes(b.image.size,NSMakeSize(20,18)));
    assert(b.target==self&&sel_isEqual(b.action,@selector(click:)));
    Phase phase=self.phase; Mode mode=self.current; ConnectionPolicy before=_plan;
    NSInteger count=_menuCount;
    NSArray *first=nil;
    for(int right=0;right<2;right++){
        NSPoint where=[b convertPoint:NSMakePoint(NSMidX(b.bounds),NSMidY(b.bounds)) toView:nil];
        NSEvent *(^event)(NSEventType)=^NSEvent *(NSEventType type){
            return [NSEvent mouseEventWithType:type location:where modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:b.window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];
        };
        // Events are confined to this throwaway test application's status button.
        [NSApp postEvent:event(right?NSEventTypeRightMouseUp:NSEventTypeLeftMouseUp) atStart:YES];
        [b.window sendEvent:event(right?NSEventTypeRightMouseDown:NSEventTypeLeftMouseDown)];
        NSEvent *up=[NSApp nextEventMatchingMask:NSEventMaskRightMouseUp|NSEventMaskLeftMouseUp untilDate:NSDate.distantPast inMode:NSDefaultRunLoopMode dequeue:YES];
        if(up)[b.window sendEvent:up];
        if(_menuCount!=count+1+right)fprintf(stderr,"glyph %ld right %d, expected %ld menus, received %ld\n",glyph,right,count+1+right,_menuCount);
        assert(_menuCount==count+1+right);
        if(!right)first=_lastTitles;
        else assert([_lastTitles isEqual:first]);
        assert(self.phase==phase && self.current==mode && memcmp(&_plan,&before,sizeof(before))==0);
    }
}
- (void)testVisibility {
    assert(self.item.visible);
    NSSwitch *toggle=[NSSwitch new];
    toggle.state=NSControlStateValueOff;[self iconChange:toggle];spin(.12);
    assert(!self.item.visible&&!_glyphTimer);
    [self applicationShouldHandleReopen:NSApp hasVisibleWindows:NO];[self cancelToolsRequest];
    assert(_page==1);
    toggle.state=NSControlStateValueOn;[self iconChange:toggle];spin(.12);
    assert(self.item.visible&&self.item.button.target==self&&self.item.button.image);
    assert(!self.worker);
    puts("PASS status item hides, reopen selects settings, restore preserves button action");
}
- (void)testIndicators {
    self.native=NO;_unlockWaits=0;
    self.phase=Idle;self.current=Off;self.issue=nil;
    _plan=(ConnectionPolicy){.enabled=true,.cable=1,.paused=true};
    assert([self glyph]==GlyphOff);
    if(displays(NO)&&!soleDisplay())assert([[self text] containsString:@"原生随航"]);
    assert([[self makeMenu] itemWithTitle:@"USB 自动连接 · 已暂停"]);
    _plan.cable=0;_plan.paused=false;
    assert([self glyph]==GlyphOff);
    self.phase=Live;self.current=Standard;
    assert([self glyph]==GlyphStandard);
    _waitingMirror=YES;assert([self glyph]==GlyphBusy);
    _waitingMirror=NO;
    puts("PASS pause belongs to USB preference only, chevrons track mirror and disappear on loss");
}
- (void)testMotion {
    NSStatusBarButton *button=self.item.button;
    self.phase=Starting;self.current=Connect;[self drawState];
    NSTimer *clock=_glyphTimer;
    assert(clock.valid);
    NSImage *first=button.image;
    NSString *label=button.accessibilityLabel;
    [self drawState];assert(clock==_glyphTimer);
    spin(.21);
    assert(button.image!=first&&[button.accessibilityLabel isEqual:label]);
    NSImage *second=button.image;
    [NSRunLoop.mainRunLoop runUntilDate:NSDate.date];
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:.21];
    while(button.image==second&&end.timeIntervalSinceNow>0)
        [NSRunLoop.mainRunLoop runMode:NSEventTrackingRunLoopMode beforeDate:end];
    assert(button.image!=second);
    for(int i=0;i<StatusFrameCount;i++){
        NSImage *frame=statusImage(GlyphBusy,i);
        assert(frame.isTemplate&&NSEqualSizes(frame.size,NSMakeSize(20,18)));
        assert(frame==statusImage(GlyphBusy,i)&&frame!=statusIcon(GlyphBusy));
    }
    self.still=YES;[self motionPreferenceChanged:nil];
    assert(!clock.valid&&!_glyphTimer&&button.image==statusIcon(GlyphBusy));
    self.still=NO;[self motionPreferenceChanged:nil];
    assert(_glyphTimer.valid);
    self.phase=Live;self.current=Standard;[self drawState];
    assert(!_glyphTimer&&button.image==statusIcon(GlyphStandard));
    [self watchTransport];
    _route=(RouteChange){LinkWired,LinkWireless,NSProcessInfo.processInfo.systemUptime,false};
    [self drawState];assert(_glyphTimer.valid&&[[self text] containsString:@"Wi-Fi"]);
    _route.to=LinkWired;[self drawState];assert(_glyphTimer.valid&&[[self text] containsString:@"USB"]);
    [_linkTimer invalidate];_linkTimer=nil;[self drawState];
    assert(!_glyphTimer&&button.image==statusIcon(GlyphStandard));
    _route=(RouteChange){0};
    self.phase=Stopping;[self drawState];assert(_glyphTimer.valid);
    [self locked:nil];assert(!_glyphTimer);
    _locked=NO;[self drawState];assert(_glyphTimer.valid);
    [self nap:nil];assert(!_glyphTimer);
    _plan.asleep=false;[self drawState];assert(_glyphTimer.valid);
    self.phase=Idle;self.current=Off;[self drawState];
    spin(.1);assert(!_glyphTimer&&button.image==statusIcon(GlyphOff));
    puts("PASS cached busy animation, menu tracking, reduced motion, in-place cable transitions and timer cleanup");
}
@end
@interface MenuChoices:PadSwitch
@property NSString *preferred;
@property NSDictionary *mockPads;
@property BOOL ready;
@property int requests;
@property NSString *saved;
@end
@implementation MenuChoices
- (BOOL)wirelessReady {return self.ready;}
- (void)launch:(Mode)mode {assert(mode==ConnectWiFi);self.requests++;self.saved=_requestedWiFi;}
- (NSString *)preferredWirelessID {return self.preferred;}
- (NSDictionary *)wirelessChoices {return self.mockPads;}
- (NSMenu *)sample {
    NSMenu *menu=[NSMenu new];
    NSMenuItem *first=[menu addItemWithTitle:@"" action:nil keyEquivalent:@""];
    first.target=self;
    [self configureWireless:first inMenu:menu];return menu;
}
- (void)test {
    NSString *a=NSUUID.UUID.UUIDString,*b=NSUUID.UUID.UUIDString;
    self.mockPads=@{};assert(![self sample].itemArray.firstObject.enabled);
    self.mockPads=@{a:@"Living Room"};
    NSMenuItem *first=[self sample].itemArray.firstObject;
    assert(first.submenu.numberOfItems==1&&[first.submenu.itemArray.firstObject.representedObject isEqual:a]);
    self.preferred=a;
    NSMenu *one=[self sample];
    first=one.itemArray.firstObject;
    assert([first.title isEqual:@"连接 iPad · Wi-Fi"]&&[first.toolTip containsString:@"Living Room"]);
    assert(one.numberOfItems==1&&[first.representedObject isEqual:a]&&sel_isEqual(first.action,@selector(connectWireless:)));
    self.ready=NO;[self connectWireless:first];assert(self.requests==0);
    self.ready=YES;[self connectWireless:first];assert(self.requests==1&&[self.saved isEqual:a]&&!_requestedWiFi);
    self.mockPads=@{a:@"Living Room",b:@"Studio"};
    NSMenu *many=[self sample];
    assert(many.numberOfItems==2&&[many.itemArray.lastObject.submenu.itemArray.firstObject.representedObject isEqual:b]);
    [self connectWireless:many.itemArray.lastObject.submenu.itemArray.firstObject];
    assert(self.requests==2&&[self.saved isEqual:b]&&!_requestedWiFi);
    self.phase=Starting;[self connectWireless:first];assert(self.requests==2);
    self.mockPads=@{b:@"Studio"};assert([self sample].itemArray.firstObject.hasSubmenu);
    self.preferred=nil;self.mockPads=@{a:@"Same",b:@"Same"};
    for(NSMenuItem *pad in [self sample].itemArray.firstObject.submenu.itemArray)assert(!pad.enabled);
    NSDictionary *safe=namedPads(@[@{@"identifier":[[NSUUID alloc]initWithUUIDString:a],@"name":@"  Test\nPad "},@{@"name":@"No ID"}]);
    assert(safe.count==1&&[safe[a] isEqual:@"Test Pad"]);
    assert(!canonicalID(@"invalid"));
    puts("PASS direct Wi-Fi menu, explicit selection, alternatives, name collisions, missing devices");
}
@end
int main(void){@autoreleasepool{
    [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyAccessory];
    [NSApp finishLaunching];
    MenuProbe *p=[MenuProbe new];
    [p applicationDidFinishLaunching:[NSNotification notificationWithName:NSApplicationDidFinishLaunchingNotification object:NSApp]];
    showEnglish=NO;spin(.18);[[MenuChoices new] test];
    [[MenuTimingProbe new] run];
    for(int i=0;i<GlyphCount;i++)[p testState:i];
    [p testIndicators];
    [p testMotion];
    [p testVisibility];
    [NSStatusBar.systemStatusBar removeStatusItem:p.item];
    printf("PASS %ld local AppKit mouse actions in %ld states, both buttons open identical menu, no status changes, tooltip & accessibility label present\n",p.menuCount,(NSInteger)GlyphCount);
}}
