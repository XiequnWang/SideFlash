// A countdown in the app gives the user a visible way to keep or release the
// primary. The mirror process enforces its own deadline even if the UI stalls.
- (void)closeConfirmation {
    [_confirmTimer invalidate];_confirmTimer=nil;
    [_confirmPanel orderOut:nil];[_confirmPanel close];_confirmPanel=nil;
}
- (void)revertPrimary:(id)sender {
    if(!_confirmPanel)return;
    [self closeConfirmation];
    if(_phase==Live&&_soloActive)[self stopThen:Off];
}
- (void)keepPrimary:(id)sender {
    if(!_confirmPanel||_phase!=Live||!_soloActive||!_control)return;
    NSError *error=nil;
    if(![_control writeData:[@"K" dataUsingEncoding:NSASCIIStringEncoding] error:&error]){
        [self revertPrimary:nil];return;
    }
    _keptCable=_plan.cable;_keptPad=displays(NO);
    _primaryKept=YES;[self closeConfirmation];[self refreshTools];
}
- (void)confirmPrimary {
    [self closeConfirmation];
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
    double deadline=NSProcessInfo.processInfo.systemUptime+15;
    __weak PadSwitch *owner=self;
    _confirmTimer=[NSTimer scheduledTimerWithTimeInterval:.5 repeats:YES block:^(NSTimer *t){
        int left=(int)ceil(deadline-NSProcessInfo.processInfo.systemUptime);
        if(left<=0){[owner revertPrimary:nil];return;}
        message.stringValue=[NSString stringWithFormat:L(@"请在 %d 秒内确认。取消或超时会关闭虚拟主屏。若画面消失，请接回显示器。",@"Confirm within %d seconds. Cancel or timeout closes the virtual display. Reconnect a monitor if the screen goes blank."),left];
    }];
    [_confirmTimer fire];[_confirmPanel center];[NSApp activate];[_confirmPanel makeKeyAndOrderFront:nil];
}
