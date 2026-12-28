// Included in PadSwitch. Sparkle owns scheduling, signature validation, download,
// replacement and rollback. A pending installation must never end a live session.
- (void)setupUpdates {
    if(![NSBundle.mainBundle objectForInfoDictionaryKey:@"SUFeedURL"])return;
    _updates=[[SPUStandardUpdaterController alloc] initWithStartingUpdater:NO updaterDelegate:self userDriverDelegate:self];
    [_updates startUpdater];
}
- (BOOL)supportsGentleScheduledUpdateReminders {return YES;}
- (BOOL)standardUserDriverShouldHandleShowingScheduledUpdate:(SUAppcastItem *)item andInImmediateFocus:(BOOL)focus {
    return _hideIcon || (focus && [self canRestartForUpdate]);
}
- (void)standardUserDriverWillHandleShowingUpdate:(BOOL)showing forUpdate:(SUAppcastItem *)item state:(SPUUserUpdateState *)state {
    _updateCheckFailed=NO;
    _newVersion=item.displayVersionString;
    [self refreshUpdates];
}
- (void)standardUserDriverWillFinishUpdateSession {
    if(!_pendingUpdate)_newVersion=nil;
    [self refreshUpdates];
}
- (BOOL)hasUpdateDesktop {
    if(!independentMain(CGMainDisplayID())||!unlockedConsole())return NO;
    ScreenID ids[32];uint32_t n=0;
    if(CGGetOnlineDisplayList(32,ids,&n)!=kCGErrorSuccess||!n||n>=32)return NO;
    for(unsigned i=0;i<n;i++){
        uint32_t v=CGDisplayVendorNumber(ids[i]),m=CGDisplayModelNumber(ids[i]);
        if((v==0x6161706c&&m==0x69506164)||(v==1439&&(m==120||m==601||m==602)))return NO;
    }
    @try {return sessionManager().connectedDevices.count==0;}
    @catch(id error){return NO;}
}
- (BOOL)canRestartForUpdate {
    return !_quitting&&!_locked&&!_plan.asleep&&!_plan.wakeWindow&&!_plan.pending&&
        !_worker&&_phase==Idle&&!_tryingPrimary&&!_soloActive&&!_confirmPanel&&!_waitingMirror&&
        !_repair&&!_unplug&&!_handoverCable&&!_keptPad&&!_probe&&!_media&&!_baseline&&[self hasUpdateDesktop];
}
- (void)clearPendingUpdate {
    [_updateWait invalidate];_updateWait=nil;
    _pendingUpdate=nil;_stableDesktop=0;_automaticInstall=NO;
}
- (void)tryPendingUpdate {
    if(!_pendingUpdate)return;
    if((_automaticInstall&&!_updates.updater.automaticallyDownloadsUpdates)||![self canRestartForUpdate]){
        _stableDesktop=0;return;
    }
    ScreenID main=CGMainDisplayID();
    if(!main||main!=_stableDesktop){_stableDesktop=main;return;}
    void (^resume)(void)=_pendingUpdate;
    [self clearPendingUpdate];
    resume();
}
- (void)waitToInstall:(void (^)(void))resume automatic:(BOOL)automatic version:(NSString *)version {
    [self clearPendingUpdate];
    _newVersion=version;
    _automaticInstall=automatic;_pendingUpdate=[resume copy];
    __weak PadSwitch *owner=self;
    _updateWait=[NSTimer scheduledTimerWithTimeInterval:2 repeats:YES block:^(NSTimer *timer){
        PadSwitch *app=owner;
        if(!app){[timer invalidate];return;}
        [app tryPendingUpdate];
    }];
    [self refreshUpdates];
}
- (BOOL)updater:(SPUUpdater *)updater willInstallUpdateOnQuit:(SUAppcastItem *)item
       immediateInstallationBlock:(void (^)(void))resume {
    // Invoked only after a verified background download. A normal user quit
    // still lets Sparkle finish the installation without an automatic restart.
    [self waitToInstall:resume automatic:YES version:item.displayVersionString];
    return YES;
}
- (BOOL)updater:(SPUUpdater *)updater shouldPostponeRelaunchForUpdate:(SUAppcastItem *)item
       untilInvokingBlock:(void (^)(void))resume {
    if([self canRestartForUpdate])return NO;
    [self waitToInstall:resume automatic:NO version:item.displayVersionString];
    return YES;
}
- (void)updaterWillRelaunchApplication:(SPUUpdater *)updater {
    // Re-check once more in applicationShouldTerminate: in case the cable
    // or desktop changes between the installation callback and AppKit quit.
    _updateRestart=YES;
}
- (void)updater:(SPUUpdater *)updater didFinishUpdateCycleForUpdateCheck:(SPUUpdateCheck)check error:(NSError *)error {
    _updateCheckFailed=error&&error.code!=SUNoUpdateError&&error.code!=SUInstallationCanceledError;
    if(error){_newVersion=nil;_updateRestart=NO;[self clearPendingUpdate];}
    dispatch_async(dispatch_get_main_queue(),^{[self refreshUpdates];});
}
- (void)checkUpdates:(id)sender {
    if(_pendingUpdate||_updateRestart||!_updates.updater.canCheckForUpdates)return;
    _updateCheckFailed=NO;
    [NSApp activate];
    [_updates checkForUpdates:sender];
    [self refreshUpdates];
}
- (void)updateChoice:(NSSwitch *)sender {
    SPUUpdater *updater=_updates.updater;
    BOOL on=sender.state==NSControlStateValueOn;
    if(sender==_dailySwitch){
        if(!on)updater.automaticallyDownloadsUpdates=NO;
        updater.automaticallyChecksForUpdates=on;
    }else if(sender==_installSwitch&&updater.automaticallyChecksForUpdates){
        updater.automaticallyDownloadsUpdates=on;
    }
    [self refreshUpdates];
}
- (void)buildUpdates:(NSView *)v {
    NSView *version=surface(v,NSMakeRect(0,201,480,90));
    NSString *release=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"]?:@"Dev";
    labelIn(version,NSMakeRect(21,48,248,22),[@"SideFlash " stringByAppendingString:release],15,NSFontWeightSemibold,NSColor.labelColor);
    _updateStatus=labelIn(version,NSMakeRect(21,19,268,22),@"",12,NSFontWeightRegular,NSColor.secondaryLabelColor);
    _checkUpdates=actionButton(version,NSMakeRect(286,25,177,40),L(@"检查更新…",@"Check for Updates…"),self,@selector(checkUpdates:));
    _checkUpdates.bezelColor=NSColor.controlAccentColor;
    NSView *prefs=surface(v,NSMakeRect(0,8,480,178));
    NSString *daily=L(@"每天检查更新",@"Check daily for updates");
    NSString *install=L(@"自动安装更新",@"Install updates automatically");
    labelIn(prefs,NSMakeRect(21,139,360,21),daily,13,NSFontWeightSemibold,NSColor.labelColor);
    _dailySwitch=switchIn(prefs,138,daily,self,@selector(updateChoice:));
    labelIn(prefs,NSMakeRect(21,113,435,20),L(@"从 GitHub 检查新版本，不发送设备标识。",@"Checks GitHub for new releases without sending device IDs."),12.5,NSFontWeightRegular,NSColor.secondaryLabelColor);
    divider(prefs,100);
    labelIn(prefs,NSMakeRect(21,65,360,21),install,13,NSFontWeightSemibold,NSColor.labelColor);
    _installSwitch=switchIn(prefs,64,install,self,@selector(updateChoice:));
    _installNote=paragraph(prefs,NSMakeRect(21,9,435,48),@"");
}
- (void)refreshUpdates {
    if(!_checkUpdates)return;
    SPUUpdater *u=_updates.updater;
    _dailySwitch.enabled=u!=nil;
    _dailySwitch.state=u.automaticallyChecksForUpdates;
    _installSwitch.enabled=u.allowsAutomaticUpdates&&u.automaticallyChecksForUpdates;
    _installSwitch.state=u.automaticallyDownloadsUpdates&&_installSwitch.enabled;
    _checkUpdates.enabled=u.canCheckForUpdates&&!_pendingUpdate&&!_updateRestart;
    NSString *status=L(@"尚未检查",@"Not checked yet");
    NSDate *last=u.lastUpdateCheckDate;
    if(last)status=[L(@"上次检查  ",@"Last checked  ") stringByAppendingString:
        [NSDateFormatter localizedStringFromDate:last dateStyle:NSDateFormatterShortStyle timeStyle:NSDateFormatterShortStyle]];
    if(_updateCheckFailed)status=L(@"更新检查失败，请重试",@"Update failed · Try again");
    if(u.sessionInProgress)status=L(@"正在检查更新…",@"Checking for updates…");
    if(_newVersion)status=[L(@"可用版本  ",@"Available  ") stringByAppendingString:_newVersion];
    if(!u)status=L(@"更新不可用",@"Updates unavailable");
    if(_pendingUpdate)status=L(@"已下载，等待安装",@"Downloaded · Waiting to install");
    if(_updateRestart)status=L(@"正在安装…",@"Installing…");
    _updateStatus.stringValue=status;
    _installNote.stringValue=_pendingUpdate&&_automaticInstall&&!u.automaticallyDownloadsUpdates?
        L(@"已下载的更新会在下次退出应用时安装。",@"This downloaded update will install when you quit SideFlash."):
        L(@"自动下载并验证更新。随航断开且主屏可用后，SideFlash 才会重启。",@"Download and verify updates in the background. SideFlash waits for Sidecar to disconnect and a monitor to be active before restarting.");
}
