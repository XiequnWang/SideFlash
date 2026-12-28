// Remember one explicit confirmation for the current USB pairing. A display
// number, USB attachment, name or wireless selection is not a stable identity.
- (NSUserDefaults *)soloPreferences {return NSUserDefaults.standardUserDefaults;}
- (NSString *)pairedPrimary {
    return canonicalID([[self soloPreferences] stringForKey:@"PairedSidecarID"]);
}
- (BOOL)remembersPrimary {
    return _allowSolo&&[[self pairedPrimary] isEqual:canonicalID([[self soloPreferences] stringForKey:confirmedSoloKey])];
}
- (NSString *)primaryDeviceOnCable:(uint64_t *)cable {
    if(!soleDisplay()||motionDisplay()!=CGMainDisplayID()||!unlockedConsole())return nil;
    *cable=soleUSBPad();
    return activePadIdentifier();
}
- (NSString *)verifiedPrimary {
    if(_quitting||_locked||!_tryingPrimary||!_soloActive||_phase!=Live||_current!=Standard)return nil;
    uint64_t cable=0;
    NSString *active=[self primaryDeviceOnCable:&cable];
    return canTransferDesktop(_plan,_allowSolo,YES,[active isEqual:[self pairedPrimary]],
        [self panelTransport]==LinkWired,cable)?active:nil;
}
- (void)closeConfirmation {
    [_confirmTimer invalidate];_confirmTimer=nil;
    [_confirmPanel orderOut:nil];[_confirmPanel close];_confirmPanel=nil;
    _confirmPair=nil;_confirmDeadline=0;
}
- (void)revertPrimary:(id)sender {
    if(!_confirmPanel)return;
    [self closeConfirmation];
    if(_phase==Live&&_soloActive)[self stopThen:Off];
}
// Both paths acknowledge the same live mirror. Its independent watchdog
// still releases a stale mirror on cable loss, topology change or app exit.
- (void)acknowledgePrimary:(NSString *)remember {
    if(_phase!=Live||!_soloActive||!_tryingPrimary||_primaryKept)return;
    if(![_control writeData:[@"K" dataUsingEncoding:NSASCIIStringEncoding] error:nil]){
        [self stopThen:Off];return;
    }
    if(remember)[[self soloPreferences] setObject:remember forKey:confirmedSoloKey];
    _keptCable=_plan.cable;_keptPad=displays(NO);
    _primaryKept=YES;[self closeConfirmation];[self refreshTools];
}
- (void)keepPrimary:(id)sender {
    if(!_confirmPanel)return;
    if(NSProcessInfo.processInfo.systemUptime>=_confirmDeadline){[self revertPrimary:nil];return;}
    NSString *verified=[self verifiedPrimary];
    [self acknowledgePrimary:[verified isEqual:_confirmPair]?verified:nil];
}
- (void)confirmPrimary {
    if(_primaryKept||_confirmPanel||_confirmTimer)return;
    [self checkPrimaryPair:4];
}
- (void)checkPrimaryPair:(int)attempts {
    if(_quitting||_locked||_plan.asleep||_phase!=Live||!_tryingPrimary||!_soloActive||_primaryKept||!_control)return;
    NSString *verified=[self verifiedPrimary];
    if([verified isEqual:canonicalID([[self soloPreferences] stringForKey:confirmedSoloKey])]){
        [self acknowledgePrimary:nil];return;
    }
    // SidecarCore can publish the active USB identity slightly after READY.
    // Give it at most one second, leaving time for the manual prompt.
    if(!verified&&attempts>0){
        __weak PadSwitch *owner=self;
        _confirmTimer=[NSTimer scheduledTimerWithTimeInterval:.25 repeats:NO block:^(NSTimer *t){
            PadSwitch *app=owner;
            if(!app||app->_confirmTimer!=t)return;
            app->_confirmTimer=nil;
            [app checkPrimaryPair:attempts-1];
        }];
        return;
    }
    [self showPrimaryConfirmation:verified];
}
- (void)showPrimaryConfirmation:(NSString *)verified {
    [self closeConfirmation];
    _confirmPair=verified;
    _confirmPanel=[[NSPanel alloc]initWithContentRect:NSMakeRect(0,0,405,165)
        styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    _confirmPanel.title=L(@"单屏显示确认",@"Confirm iPad display");
    _confirmPanel.releasedWhenClosed=NO;_confirmPanel.hidesOnDeactivate=NO;
    _confirmPanel.level=NSFloatingWindowLevel;
    NSView *v=_confirmPanel.contentView;
    labelIn(v,NSMakeRect(21,117,365,25),L(@"能在 iPad 上看到桌面吗？",@"Can you see the desktop on iPad?"),16,NSFontWeightSemibold,NSColor.labelColor);
    NSTextField *message=paragraph(v,NSMakeRect(21,59,362,50),@"");
    NSButton *back=actionButton(v,NSMakeRect(14,12,185,39),L(@"取消单屏",@"Cancel iPad only"),self,@selector(revertPrimary:));
    back.keyEquivalent=@"\e";
    actionButton(v,NSMakeRect(207,12,180,39),L(@"保留虚拟主屏",@"Keep virtual display"),self,@selector(keepPrimary:));
    _confirmDeadline=NSProcessInfo.processInfo.systemUptime+15;
    __weak PadSwitch *owner=self;
    _confirmTimer=[NSTimer scheduledTimerWithTimeInterval:.5 repeats:YES block:^(NSTimer *t){
        PadSwitch *app=owner;
        if(!app||app->_confirmTimer!=t){[t invalidate];return;}
        int left=(int)ceil(app->_confirmDeadline-NSProcessInfo.processInfo.systemUptime);
        if(left<=0){[app revertPrimary:nil];return;}
        NSString *hint=app->_confirmPair?
            L(@"保留后，下次连接这台 iPad 无需确认。",@"Choose Keep to remember this iPad."):
            L(@"未识别到已配对的 iPad，仅本次有效。",@"Couldn’t verify this iPad. This choice applies once.");
        message.stringValue=[NSString stringWithFormat:L(@"%@%d 秒内未确认会关闭虚拟主屏。若画面消失，请接回显示器。",@"%@ Without confirmation, the display closes in %d seconds. Reconnect a monitor if needed."),hint,left];
    }];
    [_confirmTimer fire];[self presentPrimaryConfirmation];
}
- (void)presentPrimaryConfirmation {
    [_confirmPanel center];[NSApp activate];[_confirmPanel makeKeyAndOrderFront:nil];
}
