// Methods of PadSwitch. Only an app-initiated display transition can arm
// protection. A lock, sleep, new command or disabled switch cancels old work.
- (MainDisplayState *)readMainDisplay {return MainDisplayState.read;}
- (BOOL)adjustingDisplays {
    return [NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier isEqual:@"com.apple.systempreferences"];
}
- (void)cancelProtection {
    [_displayTimer invalidate];_displayTimer=nil;
    _baseline=nil;_settled=nil;_tried=FixNone;_deadline=0;
    _reviewBefore=nil;_reviewLast=nil;_reviewChecks=0;_displayWarning=0;
}
- (void)finishProtection {
    [self cancelProtection];
    if(_awaitingQuit){_awaitingQuit=NO;[NSApp replyToApplicationShouldTerminate:YES];}
    else [self refreshTools];
}
- (void)protectChange:(BOOL)continuation {
    if(continuation&&_baseline)return;
    [self cancelProtection];
    if(_ignoreMain||_locked||_plan.asleep||_tryingPrimary)return;
    _baseline=[self readMainDisplay];
    if(_baseline)_deadline=NSProcessInfo.processInfo.systemUptime+45;
}
- (void)checkAfter:(double)delay {
    [_displayTimer invalidate];
    __weak PadSwitch *owner=self;
    _displayTimer=[NSTimer timerWithTimeInterval:delay repeats:NO block:^(NSTimer *t){
        PadSwitch *app=owner;
        if(!app||app->_displayTimer!=t)return;
        app->_displayTimer=nil;
        [app verifyDisplay];
    }];
    // AppKit waits for NSTerminateLater in a modal run loop. A default-mode
    // timer alone cannot deliver the checks or the final termination reply.
    [NSRunLoop.mainRunLoop addTimer:_displayTimer forMode:NSDefaultRunLoopMode];
    if(_awaitingQuit)[NSRunLoop.mainRunLoop addTimer:_displayTimer forMode:NSModalPanelRunLoopMode];
}
- (void)settleDisplay {
    if(!_baseline){[self finishProtection];return;}
    _deadline=MIN(_deadline,NSProcessInfo.processInfo.systemUptime+5);
    [self checkAfter:.55];
}
// Drop write authority before rechecking a timeout, an unsettled transition
// or an unsuccessful restore. Never hold up a quit or update for a notice.
- (void)reviewDisplayAfter:(MainDisplayState *)now {
    if(_awaitingQuit||_quitting||!displayFields(_baseline,now)){
        [self finishProtection];return;
    }
    MainDisplayState *before=_baseline;
    [self cancelProtection];
    _reviewBefore=before;_reviewLast=now;_reviewChecks=4;
    [self checkAfter:.65];
    [self refreshTools];
}
- (void)reviewDisplay {
    MainDisplayState *now=[self readMainDisplay];
    if(![_reviewBefore sameMonitor:now]||![_reviewLast.sidecar isEqual:now.sidecar]||
       (!_displayWarning&&[self adjustingDisplays])){
        [self finishProtection];return;
    }
    // An unrelated edit made later cannot turn into a new warning. Compare
    // the remaining fields individually so one recovered item can disappear.
    DisplayFields remaining=displayFields(_reviewBefore,now)&displayFields(_reviewBefore,_reviewLast);
    remaining&=~displayFields(_reviewLast,now);
    if(_displayWarning)remaining&=_displayWarning;
    if(!remaining){[self finishProtection];return;}
    _reviewLast=now;
    BOOL changed=remaining!=_displayWarning;
    _displayWarning=remaining;
    if(_reviewChecks)_reviewChecks--;
    if(_reviewChecks||(_panel.visible&&_page==1))[self checkAfter:_reviewChecks?1.5:4];
    if(changed)[self refreshTools];
}
- (void)recheckDisplayNotice {
    if(_displayWarning&&_reviewBefore)[self checkAfter:.1];
}
- (void)verifyDisplay {
    if(_ignoreMain||_locked||_plan.asleep||_tryingPrimary||_soloActive){[self finishProtection];return;}
    if(_reviewBefore){[self reviewDisplay];return;}
    if(!_baseline)return;
    MainDisplayState *now=[self readMainDisplay];
    if(![_baseline sameMonitor:now]||[self adjustingDisplays]){[self finishProtection];return;}
    BOOL expired=NSProcessInfo.processInfo.systemUptime>=_deadline;
    if(!expired&&!_settled){_settled=now;[self checkAfter:.45];return;}
    if([_baseline.sidecar isEqual:now.sidecar]){[self finishProtection];return;}
    // Only correct a stable difference after a real Sidecar topology change.
    // Never chase later edits or keep enforcing the previous desktop.
    DisplayFix differences=[now changesFrom:_baseline];
    if(!differences){[self finishProtection];return;}
    if(expired||![_settled.sidecar isEqual:now.sidecar]||[now changesFrom:_settled]||
       [_settled changesFrom:_baseline]!=differences){
        [self reviewDisplayAfter:now];return;
    }
    DisplayFix step=nextDisplayFix(differences,_tried);
    if(!step||![_baseline restore:step]){[self reviewDisplayAfter:now];return;}
    _tried|=step;_settled=nil;
    [self checkAfter:.65];
}
- (void)mainChoice:(NSSwitch *)sender {
    _ignoreMain=sender.state!=NSControlStateValueOn;
    [NSUserDefaults.standardUserDefaults setBool:_ignoreMain forKey:@"DisableMainProtection"];
    [self finishProtection];
}
