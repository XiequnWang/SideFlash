// Remember a verified USB session, not just the presence of a cable. The
// native Sidecar agent can change transport before IOKit reports removal.
- (void)recordWiredPad:(NSString *)key transport:(LinkType)link cable:(uint64_t)cable {
    if(!cable||cable!=_plan.cable)return;
    if(link==LinkWired&&[key isEqual:[self pairedPrimary]]){
        _wiredPad=key;_wiredCable=cable;
    }else if(link==LinkWireless||(key&&![key isEqual:_wiredPad])){
        _wiredPad=nil;_wiredCable=0;
    }
}
- (void)observeWiredPad {
    if(!_plan.cable||_quitting||_locked||_plan.asleep||_soloActive||_tryingPrimary)return;
    [self recordWiredPad:activePadIdentifier() transport:[self panelTransport] cable:soleUSBPad()];
}
- (void)cancelUnplug {
    if(!_unplug)return;
    [_unplugControl closeFile];_unplugControl=nil;_unplug=nil;
    if(_phase==Idle)[self settleDisplay];
}
- (BOOL)canEndWiredSession {
    return noUSBPad()&&unlockedConsole()&&independentMain(CGMainDisplayID())&&!soleDisplay();
}
- (void)endWiredSession:(NSString *)key {
    // Leave the mirror in place until Sidecar goes away. This request must
    // survive a LOST event, which tears down the ordinary mirror worker.
    NSTask *job=NSTask.new;
    job.executableURL=[NSBundle.mainBundle.bundleURL URLByAppendingPathComponent:@"Contents/Helpers/PadDriver"];
    job.arguments=@[@"disconnect-unplugged"];
    NSMutableDictionary *env=NSProcessInfo.processInfo.environment.mutableCopy;
    env[wirelessSelection]=key;job.environment=env;
    NSPipe *pipe=NSPipe.pipe;job.standardInput=pipe;
    job.standardOutput=job.standardError=NSFileHandle.fileHandleWithNullDevice;
    _unplug=job;_unplugControl=pipe.fileHandleForWriting;
    __weak PadSwitch *owner=self;
    job.terminationHandler=^(NSTask *ended){
        dispatch_async(dispatch_get_main_queue(),^{
            PadSwitch *app=owner;
            if(!app||app->_unplug!=ended)return;
            [app cancelUnplug];
            if(ended.terminationStatus&&ended.terminationStatus!=35&&displays(NO))
                [app failure:ended.terminationStatus];
            if(!displays(NO))[app checkLivePad];
            [app drawState];
        });
    };
    if(_phase==Idle)[self protectChange:NO];
    if(![job launchAndReturnError:NULL]){
        [self cancelUnplug];[self failure:16];
    }
}
- (void)handleUnplug:(uint64_t)newCable {
    NSString *key=_wiredPad;
    BOOL matched=_wiredCable&&_wiredCable==_plan.cable&&[key isEqual:[self pairedPrimary]];
    _wiredPad=nil;_wiredCable=0;
    [self cancelUnplug];
    if(!matched||newCable||_followCable||_quitting||_locked||_plan.asleep||_plan.wakeWindow||
       _soloActive||_tryingPrimary||_current==Disconnect||_current==DisconnectWiFi||
       _current==ConnectWiFi||![self canEndWiredSession])return;
    [self endWiredSession:key];
}
