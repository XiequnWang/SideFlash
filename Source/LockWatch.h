// Only an opted-in, live, paired USB mirror with an independent main display
// may be ended automatically. An ordinary manual disconnect still pauses USB.
- (void)lockChoice:(NSSwitch *)sender {
    _disconnectOnLock=sender.state==NSControlStateValueOn;
    if(!_disconnectOnLock)[self stopLockWatch];
    [NSUserDefaults.standardUserDefaults setBool:_disconnectOnLock forKey:@"DisconnectOnPadLock"];
    _nextWatch=0;
    [self drawState];
}
- (BOOL)canWatchLock {
    return _disconnectOnLock&&!_quitting&&!_locked&&!_updateRestart&&!_plan.asleep&&!_plan.wakeWindow&&
        !_plan.paused&&_plan.cable&&_phase==Live&&_current==Standard&&_worker&&_control&&
        !_soloActive&&!_tryingPrimary&&!_waitingMirror&&!_route.to&&!_repair&&!_unplug&&
        _liveLink==LinkWired&&_liveSource&&[_liveID isEqual:[self pairedPrimary]]&&
        [self hasFastMirror]&&CGDisplayMirrorsDisplay(displays(NO))==_liveSource&&
        independentMain(CGMainDisplayID())&&!soleDisplay()&&unlockedConsole()&&
        _plan.cable==soleUSBPad()&&[self panelTransport]==LinkWired&&[activePadIdentifier() isEqual:_liveID];
}
- (void)stopLockWatch {
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(syncLockWatch) object:nil];
    NSTask *task=_lockWatch;
    _lockWatch=nil;_watchCable=0;_watchSource=0;
    if(task.running)[task terminate];
}
- (void)lockWatchEnded:(NSTask *)job {
    if(job!=_lockWatch)return;
    BOOL confirmed=job.terminationReason==NSTaskTerminationReasonExit&&job.terminationStatus==PadLocked&&
        _watchCable==_plan.cable&&_watchSource==_liveSource&&[self canWatchLock];
    [self stopLockWatch];
    if(confirmed){
        _lockReturn=_plan.cable;
        [self endSession:Disconnect];
    }else{
        // A missing or unreadable flag is never a reason to disconnect.
        _nextWatch=CACurrentMediaTime()+30;
        [self syncLockWatch];
    }
}
- (void)syncLockWatch {
    if(!_disconnectOnLock&&!_lockWatch)return;
    if(_lockWatch&&(_watchCable!=_plan.cable||_watchSource!=_liveSource))[self stopLockWatch];
    if(![self canWatchLock]){[self stopLockWatch];return;}
    if(_lockWatch)return;
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(syncLockWatch) object:nil];
    double delay=_nextWatch-CACurrentMediaTime();
    if(delay>0){
        [self performSelector:@selector(syncLockWatch) withObject:nil afterDelay:delay
            inModes:@[NSDefaultRunLoopMode,NSEventTrackingRunLoopMode]];
        return;
    }
    NSTask *job=NSTask.new;
    job.executableURL=[self probeURL];
    job.arguments=@[@"--watch-lock",@(_plan.cable).stringValue];
    job.standardInput=job.standardOutput=job.standardError=NSFileHandle.fileHandleWithNullDevice;
    __weak PadSwitch *owner=self;
    job.terminationHandler=^(NSTask *ended){
        [owner performSelectorOnMainThread:@selector(lockWatchEnded:) withObject:ended waitUntilDone:NO
            modes:@[NSDefaultRunLoopMode,NSEventTrackingRunLoopMode]];
    };
    _watchCable=_plan.cable;_watchSource=_liveSource;_lockWatch=job;
    if(![job launchAndReturnError:NULL]){
        [self stopLockWatch];_nextWatch=CACurrentMediaTime()+30;[self syncLockWatch];
    }
}
- (void)finishLockDisconnect:(int)code {
    uint64_t cable=_lockReturn;_lockReturn=0;
    if(code||_quitting||_locked||!_disconnectOnLock||_plan.cable!=cable||soleUSBPad()!=cable||
       !independentMain(CGMainDisplayID())||!unlockedConsole()||_plan.asleep||_plan.paused||!_plan.enabled)return;
    _plan.retries=0;
    planStart(&_plan);
    // Require a positive unlock even if a later sample times out.
    _unlockWaits=1;
}
