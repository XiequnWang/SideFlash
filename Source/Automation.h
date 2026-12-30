// Methods of PadSwitch. All changes run on the main thread.
- (BOOL)mayTransferDesktop {
    NSString *key=canonicalID([NSUserDefaults.standardUserDefaults stringForKey:@"PairedSidecarID"]);
    return !_quitting&&!_tryingPrimary&&_phase==Live&&_current==Standard&&
        canTransferDesktop(_plan,_allowSolo,!_locked&&unlockedConsole(),[_liveID isEqual:key],
                           _liveLink==LinkWired,soleUSBPad());
}
- (void)acceptPromotedMirror {
    if(_phase!=Live||_tryingPrimary)return;
    if(![self mayTransferDesktop]||[self panelTransport]!=LinkWired||
       ![activePadIdentifier() isEqual:_liveID]||!soleDisplay()||
       _liveSource!=CGMainDisplayID()||motionDisplay()!=_liveSource){
        [self stopThen:Off];return;
    }
    _handoverCable=0;[self forgetChange];[self cancelProbe];[self cancelProtection];
    _soloActive=YES;_tryingPrimary=YES;_primaryKept=NO;
    [self drawState];[self confirmPrimary];
}
- (void)prepareSoloFallback {
    // Only when *both* the monitor and the native Sidecar display went
    // away. Do not reconnect on cancellation, sleep, or ordinary USB loss.
    if(!displays(NO)&&[self mayTransferDesktop]&&!otherDesktopExcept(0,_liveSource))
        _handoverCable=_plan.cable;
}
- (void)recoverAfterMonitorLoss {
    uint64_t cable=_handoverCable;_handoverCable=0;
    if(!cable||_phase!=Idle||_worker||_quitting||_locked||!unlockedConsole()||
       !_allowSolo||!_plan.enabled||_plan.paused||_plan.asleep||_plan.cable!=cable||
       cable!=soleUSBPad()||displays(NO)||otherDesktop(0))return;
    _plan.pending=false;
    [self launch:Connect];
}
- (void)forgetPrimary {
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(resumeDesktop) object:nil];
    _keptPad=0;_keptCable=0;
}
- (BOOL)canReuseDesktop:(ScreenID)pad cable:(uint64_t)cable {
    return pad==displays(NO)&&cable==soleUSBPad()&&unlockedConsole()&&independentMain(CGMainDisplayID())&&
        CGDisplayIsActive(pad)&&!CGDisplayIsInMirrorSet(pad)&&!CGDisplayMirrorsDisplay(pad)&&
        [self panelTransport]==LinkWired&&[activePadIdentifier() isEqual:canonicalID([NSUserDefaults.standardUserDefaults stringForKey:@"PairedSidecarID"])];
}
- (void)resumeDesktop {
    ScreenID pad=_keptPad;uint64_t cable=_keptCable;
    [self forgetPrimary];
    if(!pad||!cable||_quitting||_locked||_phase!=Idle||_worker||_issue||_probe||_media||
       !_plan.enabled||_plan.paused||_plan.pending||_plan.asleep||_plan.wakeWindow||cable!=_plan.cable)return;
    // Only recreate the secondary mirror. Never ask Sidecar to reconnect.
    if([self canReuseDesktop:pad cable:cable])[self launch:Standard];
}
- (void)scheduleAuto:(NSTimeInterval)delay {
    if(_quitting)return;
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(attemptAuto) object:nil];
    // A status menu runs a nested tracking loop. Neither the USB event nor
    // the pending request should have to wait for that menu to close.
    if(_plan.pending)[self performSelector:@selector(attemptAuto) withObject:nil afterDelay:delay
        inModes:@[NSDefaultRunLoopMode,NSEventTrackingRunLoopMode]];
}
- (BOOL)waitingForPad {
    return _unlockWaits&&_plan.pending&&_phase==Idle;
}
- (BOOL)retryingUSB {
    return _phase==Idle&&_plan.pending&&_plan.retries&&![self waitingForPad];
}
- (void)cancelUnlockCheck {
    NSTask *job=_unlockProbe;
    _unlockProbe=nil;_unlockWaits=0;_unknownReads=0;
    if(job.running)[job terminate];
}
- (void)unlockChecked:(NSTask *)job {
    // Cable changes, sleep, manual actions and opt-out invalidate the job.
    if(job!=_unlockProbe)return;
    _unlockProbe=nil;
    [self advanceAuto:job.terminationReason==NSTaskTerminationReasonExit?job.terminationStatus:41];
}
- (void)checkUnlock:(uint64_t)cable {
    NSTask *task=NSTask.new;
    task.executableURL=[self probeURL];
    task.arguments=@[@"--lock-state",@(cable).stringValue];
    task.standardInput=task.standardOutput=task.standardError=NSFileHandle.fileHandleWithNullDevice;
    __weak PadSwitch *owner=self;
    task.terminationHandler=^(NSTask *job){
        [owner performSelectorOnMainThread:@selector(unlockChecked:) withObject:job waitUntilDone:NO
            modes:@[NSDefaultRunLoopMode,NSEventTrackingRunLoopMode]];
    };
    _unlockProbe=task;
    if(![task launchAndReturnError:NULL]){_unlockProbe=nil;[self advanceAuto:41];}
}
- (void)attemptAuto { [self advanceAuto:-1]; }
- (void)advanceAuto:(int)reading {
    if(_quitting||_updateRestart||!_plan.pending||_unlockProbe)return;
    uint64_t now=soleUSBPad();
    if(now!=_plan.cable){[self usbUpdated]; return;}
    NSDictionary *state=CFBridgingRelease(CGSessionCopyCurrentDictionary());
    if(!state || [state[@"CGSSessionScreenIsLocked"] boolValue] ||
        (state[(__bridge NSString*)kCGSessionOnConsoleKey] && ![state[(__bridge NSString*)kCGSessionOnConsoleKey] boolValue])){
        // Retry only on the next unlock, never connect from a locked desktop.
        return;
    }
    if(_phase==Live){
        if(displays(NO)){_plan.pending=false;[self cancelUnlockCheck];}
        else [self scheduleAuto:1.0];
        return;
    }
    // WindowServer can briefly report a departing display after the USB
    // disconnect callback. Do not mistake it for an unlocked desktop.
    if(_phase==Idle&&_unlockWaits&&displays(NO)){
        if(_unlockWaits++<5){[self scheduleAuto:.45];return;}
        _plan.pending=false;[self cancelUnlockCheck];[self drawState];return;
    }
    if(_phase==Idle&&displays(NO)&&(soleDisplay()||currentTransport()==LinkWireless)){
        _plan.pending=false;[self cancelUnlockCheck];_soloActive=soleDisplay();[self drawState];return;
    }
    if(!requestReady(&_plan,_locked,_phase!=Idle||_worker!=nil))return;
    if(_plan.retries&&_autoTarget&&![_autoTarget isEqual:[self pairedPrimary]]){
        _plan.pending=false;[self cancelUnlockCheck];[self failure:32];[self drawState];return;
    }
    // Check before creating a virtual primary or starting a new session.
    // An existing Sidecar desktop must remain usable even if iPadOS locks.
    if(!displays(NO)){
        if(reading<0){[self checkUnlock:now];return;}
        if(reading==PadLocked||(_unlockWaits&&reading!=PadUnlocked)){
            if(++_unlockWaits==1){_issue=nil;[self drawState];}
            // Back off if the iPad stays locked at a charging desk.
            [self scheduleAuto:_unlockWaits<20?.8:_unlockWaits<60?3:10];
            return;
        }
        // Discovery can lag USB enumeration. Retry once, then preserve the
        // old path on unsupported systems unless we actually observed a lock.
        if(reading!=PadUnlocked&&_unknownReads==0){_unknownReads++;[self scheduleAuto:.7];return;}
    }
    if(takeRequest(&_plan,_locked,_phase!=Idle||_worker!=nil)){
        [self cancelUnlockCheck];
        if(!_plan.retries)_autoTarget=[self pairedPrimary];
        _autoCable=now;
        [self launch:Connect];
        if(!_worker)_autoCable=0;
    }
}
- (NSTimeInterval)usbJoinDelay {
    // The watcher already debounced the port and the driver waits for
    // Sidecar discovery. Keep the longer delay for first pairing and wake.
    if(_plan.pending&&_phase==Idle&&!_locked&&!_plan.wakeWindow&&
       [self pairedPrimary]&&!displays(NO)&&independentMain(CGMainDisplayID()))return .6;
    return 1.6;
}
- (void)usbUpdated {
    if(_quitting)return;
    uint64_t now=soleUSBPad();
    if(now==_plan.cable)return;
    [self cancelUnlockCheck];
    _handoverCable=0;
    [self forgetPrimary];
    [self cancelProbe];_seconds=0;_metrics=(LinkResult){0};_sampleLink=LinkUnknown;_probeIssue=nil;
    [self watchTransport];
    [self noteCable:now];
    _issue=nil;
    [self handleUnplug:now];
    changeCable(&_plan,now);
    if(now)[self observeWiredPad];
    if(_phase==Live&&_route.to)_plan.pending=false;
    [self drawState];[self scheduleAuto:[self usbJoinDelay]];
}
- (void)deviceNotice {
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(usbUpdated) object:nil];
    [self performSelector:@selector(usbUpdated) withObject:nil afterDelay:.55
        inModes:@[NSDefaultRunLoopMode,NSEventTrackingRunLoopMode]];
}
- (void)nap:(NSNotification *)note {
    [self cancelUnlockCheck];
    [self cancelUnplug];_wiredPad=nil;_wiredCable=0;
    _handoverCable=0;
    [self forgetPrimary];
    [self cancelProbe];
    if(_waitingMirror)[self stopThen:Off];else [self forgetChange];
    sleepNow(&_plan);[self finishProtection];
    [self drawState];
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(wakeSettled) object:nil];
}
- (void)awake:(NSNotification *)note {
    if(_quitting)return;
    [self cancelUnlockCheck];
    wakeNow(&_plan,soleUSBPad());
    if(_plan.cable)[self watchTransport];
    _issue=nil;
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(wakeSettled) object:nil];
    [self performSelector:@selector(wakeSettled) withObject:nil afterDelay:10];
    [self drawState];[self scheduleAuto:3.5];
}
- (void)wakeSettled { _plan.wakeWindow=false;[self syncLockWatch]; }
- (void)locked:(NSNotification*)n {
    [self cancelUnlockCheck];
    _locked=YES;[self cancelUnplug];_wiredPad=nil;_wiredCable=0;
    _handoverCable=0;[self forgetPrimary];[self finishProtection];[self cancelProbe];
    if(_waitingMirror)[self stopThen:Off];else [self forgetChange];
    [self drawState];
}
- (void)unlocked:(NSNotification*)n {
    _locked=NO;[self watchTransport];[self usbUpdated];[self drawState];[self scheduleAuto:1.5];
}
// Also watch from AppKit, whose display list is updated by WindowServer.
// Debounce reconfiguration so a transient mode change cannot cancel a link.
- (void)checkLivePad {
    if(_quitting)return;
    if(_phase==Idle && _soloActive){
        if(!displays(NO)){_soloActive=NO;[self usbUpdated];lostConnection(&_plan);}
        else _soloActive=soleDisplay();
        [self drawState];return;
    }
    if(_phase==Live&&_tryingPrimary&&(!soleDisplay()||!_plan.cable)){
        [self usbUpdated];
        if(!displays(NO))lostConnection(&_plan);
        [self stopThen:Off];return;
    }
    if(_phase!=Live||displays(NO)||_waitingMirror)return;
    [self usbUpdated];
    if(_route.to&&!_soloActive&&[self canFollowCable]){
        // AppKit can see a removal before either headless process. Do not
        // wait for a CoreGraphics callback that might never arrive.
        if([_control writeData:[@"H" dataUsingEncoding:NSASCIIStringEncoding] error:nil]){
            [self lostMirror];return;
        }
    }
    [self prepareSoloFallback];
    if(!_handoverCable)lostConnection(&_plan);
    [self stopThen:Off];
}
- (void)screensChanged:(NSNotification *)n {
    [self recheckDisplayNotice];
    if(_plan.cable&&_phase==Idle&&displays(NO))[self watchTransport];
    if(_lastDisplay && _lastDisplay!=motionDisplay()){
        _seconds=0;_metrics=(LinkResult){0};_sampleLink=LinkUnknown;_probeIssue=nil;[self cancelProbe];
    }
    if(_phase==Idle&&displays(NO)&&(_issueCode==31||_issueCode==USBTargetNotReady||(_issueCode>=45&&_issueCode<=49)))_issue=nil;
    if(_phase==Idle&&soleDisplay())_soloActive=YES;
    [self drawState];
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(checkLivePad) object:nil];
    if((_phase==Live || _soloActive) && !_quitting)
        [self performSelector:@selector(checkLivePad) withObject:nil afterDelay:_route.to?.25:1.0];
}
- (void)setupAuto {
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(screensChanged:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    NSNotificationCenter *nc=NSWorkspace.sharedWorkspace.notificationCenter;
    [nc addObserver:self selector:@selector(nap:) name:NSWorkspaceWillSleepNotification object:nil];
    [nc addObserver:self selector:@selector(awake:) name:NSWorkspaceDidWakeNotification object:nil];
    [nc addObserver:self selector:@selector(locked:) name:NSWorkspaceSessionDidResignActiveNotification object:nil];
    [nc addObserver:self selector:@selector(unlocked:) name:NSWorkspaceSessionDidBecomeActiveNotification object:nil];
    NSDistributedNotificationCenter *dc=NSDistributedNotificationCenter.defaultCenter;
    [dc addObserver:self selector:@selector(locked:) name:@"com.apple.screenIsLocked" object:nil];
    [dc addObserver:self selector:@selector(unlocked:) name:@"com.apple.screenIsUnlocked" object:nil];
    _watcher=[USBPadWatcher new];
    __weak PadSwitch *owner=self;
    if(![_watcher watch:^{ [owner deviceNotice]; }]){
        _watcher=nil;
        _fallback=[NSTimer timerWithTimeInterval:5 repeats:YES block:^(NSTimer *t){ [owner usbUpdated]; }];
        _fallback.tolerance=1;
        [NSRunLoop.mainRunLoop addTimer:_fallback forMode:NSRunLoopCommonModes];
    }
    _soloActive=soleDisplay();
    _followCable=![NSUserDefaults.standardUserDefaults boolForKey:@"DisableCableHandoff"];
    _plan.cable=soleUSBPad();
    if(_plan.cable){[self observeWiredPad];[self watchTransport];}
    setAutomatic(&_plan,![NSUserDefaults.standardUserDefaults boolForKey:@"DisableUSBAutoJoin"]);
    // An in-app restart must not undo a manual USB disconnect.
    NSArray *resume=[NSUserDefaults.standardUserDefaults arrayForKey:@"PauseDuringUpdate"];
    if(resume){
        if(resume.count==2&&[resume[0] isKindOfClass:NSNumber.class]&&[resume[1] isKindOfClass:NSDate.class]&&
           _plan.cable&&_plan.cable==[resume[0] unsignedLongLongValue]&&fabs([resume[1] timeIntervalSinceNow])<120)
            pauseConnection(&_plan);
        [NSUserDefaults.standardUserDefaults removeObjectForKey:@"PauseDuringUpdate"];
    }
    [self drawState];
    [self scheduleAuto:.45];
}
- (void)autoChoice:(id)sender {
    [self usbUpdated];
    [self cancelUnlockCheck];
    setAutomatic(&_plan,!_plan.enabled);
    [NSUserDefaults.standardUserDefaults setBool:!_plan.enabled forKey:@"DisableUSBAutoJoin"];
    if(_phase==Live)_plan.pending=false;
    _issue=nil;
    [self drawState];[self scheduleAuto:.25];
}
- (void)disconnect:(id)sender {
    if((_phase!=Live && _phase!=Idle)||soleDisplay())return;
    Mode action=currentTransport()==LinkWireless?DisconnectWiFi:Disconnect;
    if(action==DisconnectWiFi&&!noUSBPad())return;
    pauseConnection(&_plan);
    [self endSession:action];
}
- (void)endSession:(Mode)action {
    _handoverCable=0;
    if(_phase==Live&&_worker&&!_soloActive&&!_waitingMirror){
        [self protectChange:NO];
        [self forgetChange];[self cancelProbe];_phase=Stopping;_queued=Off;
        _current=action;[self drawState];
        NSData *message=[(action==Disconnect?@"U":@"W") dataUsingEncoding:NSASCIIStringEncoding];
        if(![_control writeData:message error:nil]){[self failure:36];[self stopThen:Off];}
    }
    else if(_phase==Idle&&displays(NO))[self launch:action];
    else [self drawState];
}
