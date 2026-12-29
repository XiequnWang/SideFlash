#define main originalSwitch
#include "Source/Switch.m"
#undef main
#import <assert.h>
@interface ProbeDouble : NSObject
@property(getter=isRunning) BOOL running;
@property BOOL cancelled;
@property int terminationStatus;
@end
@implementation ProbeDouble
- (void)terminate {self.cancelled=YES;self.running=NO;}
@end
@interface TestPanel:PadSwitch
@property BOOL mockWireless;
@property PanelSupport mockPanel;
@end
@implementation TestPanel
- (PanelSupport)panelSupport {return self.mockPanel;}
- (BOOL)hasFastMirror {return self.phase==Live&&!_waitingMirror;}
- (LinkType)panelTransport { return self.mockWireless?LinkWireless:LinkWired; }
- (void)checkSoloTitle:(NSString *)name {
    assert([_soloSwitch.accessibilityLabel isEqual:name]);
    NSTextField *title=nil;
    for(NSView *view in _soloSwitch.superview.subviews){
        if([view isKindOfClass:NSTextField.class]&&[[(NSTextField *)view stringValue] isEqual:name])title=(NSTextField *)view;
    }
    assert(title&&NSWidth(title.frame)>=[title.cell cellSize].width);
}
- (void)test {
    assert(panelForModel(@"iPad13,8")==PanelProMotion&&panelForModel(@"iPad7,3")==PanelProMotion);
    assert(panelForModel(@"iPad17,4")==PanelProMotion&&panelForModel(@"iPad16,5")==PanelProMotion);
    assert(panelForModel(@"iPad6,7")==Panel60&&panelForModel(@"iPad16,8")==Panel60&&panelForModel(@"iPad13,18")==Panel60);
    assert(panelForModel(@"iPad16,1")==Panel60&&panelForModel(@"iPad15,7")==Panel60);
    assert(panelForModel(@"iPad18,3")==PanelUnknown&&panelForModel(@"iPad Pro")==PanelUnknown);
    assert(panelForModel(nil)==PanelUnknown&&panelForModel(@"iPad13,8x")==PanelUnknown);
    assert(connectedPanel(@[@{@"model":@"iPad13,8"}])==PanelProMotion);
    assert(connectedPanel(@[@{@"model":@"iPad13,8"},@{@"model":@"iPad13,1"}])==PanelUnknown);
    assert(connectedPanel(@[NSNull.null])==PanelUnknown&&connectedPanel(@[])==PanelUnknown);
    self.mockPanel=PanelProMotion;
    puts("PASS ProMotion, 60 Hz and unknown iPad models including older Pro and ambiguous devices");
    NSRect work=NSMakeRect(-1440,50,1440,850),rect=NSMakeRect(-1180,98,524,676);
    assert(NSEqualRects(settingsFrame(rect,work,NO),rect));
    assert(NSContainsRect(work,settingsFrame(NSOffsetRect(rect,2080,50),work,NO)));
    assert(NSContainsRect(work,settingsFrame(NSOffsetRect(rect,0,-134),work,NO)));
    assert(NSMaxY(settingsFrame(rect,NSMakeRect(0,0,500,480),YES))==480);
    _panel=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,524,568) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    _panel.releasedWhenClosed=NO;
    _plan.cable=1;self.phase=Live;self.current=Standard;
    [self buildTools];
    assert(!_probe && !_motion && _displayFPS.stringValue.length==1);
    assert([_checkButton.title isEqual:@"检测帧率"]);
    [self checkSoloTitle:@"iPad 单屏"];
    if(displays(NO)){
        self.mockPanel=Panel60;[self refreshTools];
        assert([_modeLine.stringValue containsString:@"最高 60 Hz"]&&[_modeLine.toolTip containsString:@"单屏"]);
        assert([[self makeMenu] itemWithTitle:@"关闭虚拟屏"]&&![[self makeMenu] itemWithTitle:@"关闭高刷"]);
        assert([[self makeMenu] itemWithTitle:@"iPad 屏幕最高 60 Hz"]);
        self.mockPanel=PanelUnknown;[self refreshTools];
        assert([_modeLine.stringValue containsString:@"未确认"]&&[[self makeMenu] itemWithTitle:@"未确认 iPad 刷新率"]);
        showEnglish=YES;self.mockPanel=Panel60;[self refreshTools];
        assert([_modeLine.stringValue containsString:@"limited to 60 Hz"]&&[[self makeMenu] itemWithTitle:@"Turn off virtual display"]);
        assert([_modeLine.cell cellSize].width<NSWidth(_modeLine.bounds));
        self.mockPanel=PanelProMotion;[self refreshTools];
        assert(![_modeLine.stringValue containsString:@"limited"]&&[_modeLine.toolTip containsString:@"ProMotion"]);
        puts("PASS bilingual menu and settings capability messages update on device change");
    }
    showEnglish=YES;[self buildTools];
    [self checkSoloTitle:@"iPad only"];
    assert([_checkButton.title isEqual:@"Test FPS"] && [[self makeMenu] itemWithTitle:@"Turn off high refresh"]);
    assert([[self makeMenu] itemWithTitle:@"Settings…"]);
    assert(_tabs.segmentCount==4&&_pages.count==4);
    assert([_checkUpdates.title isEqual:@"Check for Updates…"]&&!_checkUpdates.enabled);
    assert(_mainSwitch.state==NSControlStateValueOn&&[_mainNote.stringValue containsString:@"HDR"]);
    assert(_positionSwitch.enabled&&_positionSwitch.state==NSControlStateValueOn&&[_positionSwitch.toolTip containsString:@"one monitor"]);
    assert([_positionSwitch isDescendantOf:_advancedOptions]&&[_mainSwitch isDescendantOf:_advancedOptions]);
    assert(!_lockSwitch.state&&[_lockSwitch.accessibilityLabel isEqual:@"Disconnect when iPad locks"]);
    assert([_lockNote.cell cellSize].width<=NSWidth(_lockNote.frame));
    for(NSView *control in @[_scales,_soloSwitch,_lockSwitch,_iconSwitch,_keySwitch,_loginSwitch])
        assert(![control isDescendantOf:_advancedOptions]);
    assert(_advancedOptions.hidden&&!_advancedOpen&&[_advancedButton.title containsString:@"Advanced"]);
    assert([[self soloSteps] containsString:@"USB auto-connect"]&&[[self soloSteps] containsString:@"Keep virtual display"]);
    _reviewBefore=[MainDisplayState new];[self refreshTools];
    assert(![_advancedButton.title containsString:@"Check main display"]);
    assert([_mainNote.stringValue containsString:@"Rechecking"]&&[_mainNote.textColor isEqual:NSColor.secondaryLabelColor]);
    _displayWarning=FieldHDR|FieldRefresh;[self refreshTools];
    assert([_advancedButton.title containsString:@"Check main display"]&&_advancedOptions.hidden);
    assert([_mainNote.stringValue containsString:@"refresh rate, HDR"]&&[_mainNote.stringValue containsString:@"System Settings"]);
    assert(![_mainNote.stringValue containsString:@"resolution"]&&[_mainNote.textColor isEqual:NSColor.systemOrangeColor]);
    _displayWarning=FieldHDR|FieldResolution|FieldScaling|FieldProfile|FieldRefresh;
    [self refreshTools];assert([_mainNote sizeThatFits:NSMakeSize(NSWidth(_mainNote.frame),1000)].height<=NSHeight(_mainNote.frame));
    showEnglish=NO;[self refreshTools];
    assert([_mainNote.stringValue containsString:@"分辨率、缩放、刷新率、HDR、色彩描述文件"]);
    assert([_mainNote sizeThatFits:NSMakeSize(NSWidth(_mainNote.frame),1000)].height<=NSHeight(_mainNote.frame));
    showEnglish=YES;[self finishProtection];
    assert(![_advancedButton.title containsString:@"Check main display"]);
    assert([_mainNote.textColor isEqual:NSColor.secondaryLabelColor]&&![_mainNote.stringValue containsString:@"System Settings"]);
    puts("PASS bilingual display warnings, full field list fits and normal hint returns");
    for(int i=3;i>=0;i--){
        _tabs.selectedSegment=i;[self selectPage:_tabs];
        for(int j=0;j<4;j++)assert(_pages[j].hidden==(i!=j));
        assert(NSHeight(_panel.contentView.bounds)==(i==0?353:i==1?591:i==2?437:568));
        assert(NSContainsRect(_panel.contentView.bounds,_pages[i].frame));
        if(i==1){
            assert(!_advancedButton.hiddenOrHasHiddenAncestor&&_mainSwitch.hiddenOrHasHiddenAncestor);
            NSRect closed=_pages[1].frame;
            [_advancedButton performClick:nil];
            assert(_advancedOpen&&!_advancedOptions.hidden&&!_positionSwitch.hiddenOrHasHiddenAncestor);
            assert(NSHeight(_panel.contentView.bounds)==738&&NSContainsRect(_panel.contentView.bounds,_pages[1].frame));
            assert(NSMaxY(_advancedOptions.frame)<=NSMinY(_advancedButton.superview.frame));
            assert(_mainSwitch.state&&_positionSwitch.state);
            showEnglish=NO;[self buildTools];
            assert([_advancedButton.title containsString:@"高级设置"]&&!_advancedOptions.hidden&&NSHeight(_panel.contentView.bounds)==738);
            assert([_lockSwitch.accessibilityLabel isEqual:@"iPad 锁屏时断开随航"]);
            showEnglish=YES;[self buildTools];[_advancedButton performClick:nil];
            assert(!_advancedOpen&&_advancedOptions.hidden&&NSEqualRects(_pages[1].frame,closed));
            assert(NSHeight(_panel.contentView.bounds)==591&&_mainSwitch.state&&_positionSwitch.state);
            puts("PASS compact settings, expansion, language rebuild, collapsed warning and restored layout");
        }
    }
    assert(_iconSwitch.state==NSControlStateValueOn&&_actionsButton.hidden);
    _iconSwitch.state=NSControlStateValueOff;[self iconChange:_iconSwitch];
    assert(_hideIcon&&!_actionsButton.hidden&&[NSUserDefaults.standardUserDefaults boolForKey:@"HideMenuBarIcon"]);
    assert([[self makeMenu] itemWithTitle:@"Quit"]);
    [self applicationShouldHandleReopen:NSApp hasVisibleWindows:NO];[self cancelToolsRequest];
    assert(_page==1&&_tabs.selectedSegment==1);
    _iconSwitch.state=NSControlStateValueOn;[self iconChange:_iconSwitch];
    assert(!_hideIcon&&_actionsButton.hidden);
    _tabs.selectedSegment=0;[self selectPage:_tabs];
    puts("PASS hidden icon, menu access, reopen to settings and restore");
    for(int i=0;i<4;i++){
        ProbeDouble *d=[ProbeDouble new];d.running=YES;
        _probe=(NSTask *)d;
        if(i==0)[self windowWillClose:[NSNotification notificationWithName:NSWindowWillCloseNotification object:_panel]];
        if(i==1)[self locked:nil];
        if(i==2)[self nap:nil];
        if(i==3){_tabs.selectedSegment=2;[self selectPage:_tabs];}
        assert(d.cancelled && !_probe && !_motion);
        [self completedProbe:(NSTask *)d data:[@"1441 1336 12.006615" dataUsingEncoding:NSASCIIStringEncoding]];
        assert(!_seconds);
    }
    _locked=NO;_plan.asleep=false;
    _lastDisplay=motionDisplay();_sampleLink=LinkWired;
    ProbeDouble *job=[ProbeDouble new];
    _probe=(NSTask *)job;
    [self completedProbe:(NSTask *)job data:[@"no sample" dataUsingEncoding:NSASCIIStringEncoding]];
    assert(!_seconds && _probeIssue.length);
    _probeIssue=nil;
    if(_lastDisplay){
        _metrics=(LinkResult){.seconds=10,.encoded=101,.rtt=2.5,.rttCount=2};
        _probe=(NSTask *)job;
        [self completedProbe:(NSTask *)job data:[@"1441 1336 12.006615" dataUsingEncoding:NSASCIIStringEncoding]];
        assert([_displayFPS.stringValue isEqual:@"111.3"] && [_rttValue.stringValue isEqual:@"2.5"] && [_hint.stringValue containsString:@"120.0"]);
        self.mockWireless=YES;[self refreshTools];
        assert([_linkBadge.stringValue isEqual:@"Wi-Fi"]&&_checkButton.enabled);
        assert([_displayFPS.stringValue isEqual:@"—"] && ![[self makeMenu] itemWithTitle:@"Request 120 FPS"]);
        assert([[self makeMenu] itemWithTitle:@"Turn off high refresh"].enabled);
        assert([_rttValue.stringValue isEqual:@"—"]);
        _sampleLink=LinkWireless;[self refreshTools];
        assert([_displayFPS.stringValue isEqual:@"101.0"]&&[_fpsCaption.stringValue containsString:@"Mac"]);
        ProbeDouble *stream=[ProbeDouble new];stream.running=YES;_media=(NSTask *)stream;
        self.mockWireless=NO;[self checkTransport];
        assert(stream.cancelled&&!_media&&!_metrics.seconds&&!_seconds);
        [self completedMedia:(NSTask *)stream result:(LinkResult){.seconds=5}];
        assert(!_metrics.seconds);
        puts("PASS Wi-Fi enables Mac encoding and handoff cancels mixed samples");
    }
    _allowSolo=YES;_plan.enabled=YES;[self refreshTools];
    if(![NSUserDefaults.standardUserDefaults stringForKey:@"PairedSidecarID"].length){
        assert([_soloNote.stringValue containsString:@"pair your iPad"]);
        [NSUserDefaults.standardUserDefaults registerDefaults:@{@"PairedSidecarID":@"test"}];
        [self refreshTools];
    }
    assert([_soloSwitch isKindOfClass:NSSwitch.class]&&_soloSwitch.state==NSControlStateValueOn);
    assert([_soloNote.stringValue containsString:@"15 seconds"]&&[_soloNote.stringValue containsString:@"120 Hz"]);
    assert(![[self soloSteps] containsString:@"Native Sidecar"]);
    showEnglish=NO;assert(![[self soloSteps] containsString:@"原生随航"]);showEnglish=YES;
    _tryingPrimary=YES;
    _soloActive=YES;self.phase=Live;self.current=Standard;
    NSPipe *ack=NSPipe.pipe;
    self.control=ack.fileHandleForWriting;
    _confirmPanel=[[NSPanel alloc]initWithContentRect:NSMakeRect(0,0,405,165) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    _confirmPanel.releasedWhenClosed=NO;
    _confirmDeadline=NSProcessInfo.processInfo.systemUptime+15;
    [self keepPrimary:nil];
    assert(!_confirmPanel&&self.phase==Live&&_primaryKept);
    assert(!_positionSwitch.enabled&&!_soloSwitch.enabled&&!_lockSwitch.enabled&&[_soloNote.stringValue containsString:@"Reconnect"]);
    assert(![[self makeMenu] itemWithTitle:@"iPad only · 120 Hz"].enabled);
    [self turnOffHighRefresh:nil];assert(self.phase==Live);
    [self.control closeFile];
    assert([[ack.fileHandleForReading readDataToEndOfFile] isEqual:[@"K" dataUsingEncoding:NSASCIIStringEncoding]]);
    ack=NSPipe.pipe;self.control=ack.fileHandleForWriting;
    _confirmPanel=[[NSPanel alloc]initWithContentRect:NSMakeRect(0,0,405,165) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    _confirmPanel.releasedWhenClosed=NO;
    [self revertPrimary:nil];
    assert(!_confirmPanel&&self.phase==Stopping&&self.queued==Off&&!self.control);
    assert(![ack.fileHandleForReading readDataToEndOfFile].length);
    puts("PASS primary acknowledgement, release via pipe EOF and no forced reconnect");
    [_panel close];
    puts("PASS bilingual panel, no automatic measurement, close/lock/sleep cancellation, stale results and missing data");
}
@end
int main(void){@autoreleasepool{
    [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyAccessory];
    [NSApp finishLaunching];
    TestPanel *panel=[TestPanel new];
    [panel test];
    return 0;
}}
