// Methods of PadSwitch. Only an app-initiated display transition can arm
// protection. A lock, sleep, new command or disabled switch cancels old work.
- (MainDisplayState *)readMainDisplay {return MainDisplayState.read;}
- (BOOL)adjustingDisplays {
    return [NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier isEqual:@"com.apple.systempreferences"];
}
- (void)cancelProtection {
    [_displayTimer invalidate];_displayTimer=nil;
    _baseline=nil;_settled=nil;_tried=FixNone;_deadline=0;
}
- (void)endProtection:(BOOL)failed {
    [self cancelProtection];
    _displayWarning=failed;
    if(_awaitingQuit){_awaitingQuit=NO;[NSApp replyToApplicationShouldTerminate:YES];}
    else [self refreshTools];
}
- (void)protectChange:(BOOL)continuation {
    if(continuation&&_baseline)return;
    [self cancelProtection];
    if(_ignoreMain||_locked||_plan.asleep||_tryingPrimary)return;
    _displayWarning=NO;
    _baseline=[self readMainDisplay];
    if(_baseline)_deadline=NSProcessInfo.processInfo.systemUptime+45;
}
- (void)checkAfter:(double)delay {
    [_displayTimer invalidate];
    __weak PadSwitch *owner=self;
    _displayTimer=[NSTimer timerWithTimeInterval:delay repeats:NO block:^(NSTimer *t){
        [owner verifyDisplay];
    }];
    // AppKit waits for NSTerminateLater in a modal run loop. A default-mode
    // timer alone cannot deliver the checks or the final termination reply.
    [NSRunLoop.mainRunLoop addTimer:_displayTimer forMode:NSDefaultRunLoopMode];
    if(_awaitingQuit)[NSRunLoop.mainRunLoop addTimer:_displayTimer forMode:NSModalPanelRunLoopMode];
}
- (void)settleDisplay {
    if(!_baseline){[self endProtection:NO];return;}
    _deadline=MIN(_deadline,NSProcessInfo.processInfo.systemUptime+5);
    [self checkAfter:.55];
}
- (void)verifyDisplay {
    if(!_baseline||_ignoreMain||_locked||_plan.asleep){[self endProtection:NO];return;}
    if(NSProcessInfo.processInfo.systemUptime>_deadline){[self endProtection:YES];return;}
    MainDisplayState *now=[self readMainDisplay];
    if(![_baseline sameMonitor:now]){[self endProtection:NO];return;}
    if(!_settled){_settled=now;[self checkAfter:.45];return;}
    // Only correct a stable difference after a real Sidecar topology change.
    // Never chase later edits or keep enforcing the previous desktop.
    if([_baseline.sidecar isEqual:now.sidecar]||![_settled.sidecar isEqual:now.sidecar]||
       [now changesFrom:_settled]||[self adjustingDisplays]){
        [self endProtection:[now changesFrom:_baseline]!=FixNone];return;
    }
    DisplayFix differences=[now changesFrom:_baseline];
    if(!differences){[self endProtection:NO];return;}
    DisplayFix step=nextDisplayFix(differences,_tried);
    if(!step||![_baseline restore:step]){[self endProtection:YES];return;}
    _tried|=step;_settled=nil;
    [self checkAfter:.65];
}
- (void)mainChoice:(NSSwitch *)sender {
    _ignoreMain=sender.state!=NSControlStateValueOn;
    [NSUserDefaults.standardUserDefaults setBool:_ignoreMain forKey:@"DisableMainProtection"];
    [self endProtection:NO];
}
