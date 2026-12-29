// Included in PadSwitch. Frame measurements start only on user request.
- (void)notice:(NSString *)text {
    NSAlert *alert=[NSAlert new];
    alert.messageText=text;
    [alert beginSheetModalForWindow:_panel completionHandler:nil];
}
- (void)loginChange:(NSSwitch *)sender {
    SMAppService *service=SMAppService.mainAppService;
    if(service.status==SMAppServiceStatusRequiresApproval){
        [SMAppService openSystemSettingsLoginItems];[self refreshTools];return;
    }
    NSError *error=nil;
    BOOL ok=sender.state==NSControlStateValueOn?[service registerAndReturnError:&error]:[service unregisterAndReturnError:&error];
    if(!ok)[self notice:error.localizedDescription?:L(@"无法更新登录项",@"Could not update login items")];
    else if(service.status==SMAppServiceStatusRequiresApproval)[SMAppService openSystemSettingsLoginItems];
    [self refreshTools];
}
- (BOOL)registerPanelKey {
    if(_hotkey)return YES;
    if(!_keyHandler){
        EventTypeSpec type={kEventClassKeyboard,kEventHotKeyPressed};
        if(InstallEventHandler(GetApplicationEventTarget(),showPanelKey,1,&type,(__bridge void *)self,&_keyHandler)!=noErr)return NO;
    }
    return RegisterEventHotKey(kVK_ANSI_I,cmdKey|optionKey|controlKey,(EventHotKeyID){'SFRH',1},
                               GetApplicationEventTarget(),0,&_hotkey)==noErr;
}
- (void)hotkeyChange:(NSSwitch *)sender {
    if(sender.state && ![self registerPanelKey]){
        [self notice:L(@"快捷键已被占用",@"This shortcut is unavailable")];
    }else if(!sender.state&&_hotkey){
        UnregisterEventHotKey(_hotkey);_hotkey=NULL;
    }
    [NSUserDefaults.standardUserDefaults setBool:_hotkey!=NULL forKey:@"PanelShortcut"];
    [self refreshTools];
}
- (void)showActions:(NSButton *)sender {
    NSMenu *menu=[self makeMenu];
    [self presentMenu:menu at:NSMakePoint(NSMaxX(sender.bounds)-menu.size.width,-4) inView:sender];
}
- (void)positionChoice:(NSSwitch *)sender {
    [NSUserDefaults.standardUserDefaults setBool:sender.state==NSControlStateValueOn forKey:@"SyncSidecarPosition"];
}
- (void)iconChange:(NSSwitch *)sender {
    _hideIcon=sender.state!=NSControlStateValueOn;
    [NSUserDefaults.standardUserDefaults setBool:_hideIcon forKey:@"HideMenuBarIcon"];
    _item.visible=!_hideIcon;
    [self drawState];
}
- (void)scaleChange:(NSPopUpButton *)sender {
    if(_probe||_media||soleDisplay()||(_phase!=Idle&&_phase!=Live))return;
    NSInteger i=sender.indexOfSelectedItem;
    if(i<0 || i>(NSInteger)_choices.count || ![_choices isEqual:scaleChoices(displays(NO))]){
        [self refreshTools];return;
    }
    NSString *key=scaleStoreKey(_choices);
    NSUserDefaults *store=scaleStore();
    NSString *choice=i?_choices[i-1]:nil;
    NSString *last=[store stringForKey:key];
    if(choice==last || [choice isEqual:last])return;
    if(choice)[store setObject:choice forKey:key];
    else [store removeObjectForKey:key];
    [store synchronize];
    // Switching between a named size and Match Sidecar often resolves to
    // the same desktop. In that case leave the mirror completely untouched.
    ScreenID target=motionDisplay();
    if(_phase==Live&&target&&!sameGeometry(readGeometry(target),preferredGeometry(displays(NO))))
        [self stopThen:Standard];
    else [self refreshTools];
}
- (void)languageChange:(NSPopUpButton *)sender {
    showEnglish=sender.indexOfSelectedItem==1;
    [NSUserDefaults.standardUserDefaults setBool:showEnglish forKey:@"EnglishUI"];
    if(_issue)[self failure:_issueCode];
    _probeIssue=nil;
    [self buildTools];[self drawState];
}
#include "Pages.h"
- (NSScreen *)invokingScreen {
    NSPoint cursor=NSEvent.mouseLocation;
    for(NSScreen *screen in NSScreen.screens)if(NSPointInRect(cursor,screen.frame))return screen;
    return NSScreen.mainScreen?:NSScreen.screens.firstObject;
}
- (void)cancelToolsRequest {
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(presentTools) object:nil];
    _requestedScreen=nil;
}
- (void)showTools:(id)sender {
    if(_quitting||_locked||_plan.asleep)return;
    [self cancelToolsRequest];
    _requestedScreen=[self invokingScreen].deviceDescription[@"NSScreenNumber"];
    // The status menu is still tracking when it sends the action. Present
    // once, in the next regular event loop, after the menu gives up focus.
    [self performSelector:@selector(presentTools) withObject:nil afterDelay:0 inModes:@[NSDefaultRunLoopMode]];
}
- (void)presentTools {
    NSNumber *target=_requestedScreen;_requestedScreen=nil;
    if(_quitting||_locked||_plan.asleep)return;
    NSScreen *screen=nil;
    for(NSScreen *s in NSScreen.screens){
        if([s.deviceDescription[@"NSScreenNumber"] isEqual:target]){screen=s;break;}
    }
    if(!screen)screen=[self invokingScreen];
    BOOL first=!_panel;
    if(first){
        // A menu bar app can be denied foreground activation. A nonactivating
        // panel can take keyboard focus independently, at normal window level.
        NSPanel *panel=[[NSPanel alloc]initWithContentRect:NSMakeRect(0,0,524,568)
            styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|
                      NSWindowStyleMaskNonactivatingPanel
            backing:NSBackingStoreBuffered defer:NO];
        panel.hidesOnDeactivate=NO;panel.becomesKeyOnlyIfNeeded=NO;
        panel.collectionBehavior=NSWindowCollectionBehaviorMoveToActiveSpace|NSWindowCollectionBehaviorFullScreenAuxiliary;
        panel.releasedWhenClosed=NO;panel.delegate=self;
        _panel=panel;[self buildTools];
    }
    if(NSApp.hidden)[NSApp unhideWithoutActivation];
    if(_panel.miniaturized)[_panel deminiaturize:nil];
    if(screen){
        NSRect frame=settingsFrame(_panel.frame,screen.visibleFrame,first);
        if(!NSEqualRects(frame,_panel.frame))[_panel setFrameOrigin:frame.origin];
    }
    [_panel makeKeyAndOrderFront:nil];
    [_panel orderFrontRegardless];
    if(_panel.attachedSheet)[_panel.attachedSheet makeKeyWindow];
    [self recheckDisplayNotice];
    if(!first)[self refreshTools];
}
- (void)windowWillClose:(NSNotification *)note {
    if(note.object==_panel){[self cancelToolsRequest];[self cancelProbe];}
}
- (void)windowDidBecomeKey:(NSNotification *)note {
    if(note.object==_panel){[self recheckDisplayNotice];[self refreshTools];}
}
- (LinkType)panelTransport { return currentTransport(); }
- (void)refreshTools {
    if(!_panel)return;
    [self refreshUpdates];
    BOOL active=_phase==Live, ready=(_phase==Idle||active)&&!_waitingMirror,testing=_probe||_media;
    ScreenID actual=motionDisplay();
    ScreenID pad=displays(NO);
    BOOL solo=soleDisplay();
    LinkType link=pad?[self panelTransport]:LinkUnknown;
    BOOL confirmed=solo&&active&&_soloActive&&_tryingPrimary&&_primaryKept&&!_confirmPanel&&
        actual&&CGDisplayIsMain(actual)&&_plan.cable==soleUSBPad();
    BOOL wired=allowUSBMeter(link,_plan.cable!=0,solo,confirmed);
    BOOL wireless=link==LinkWireless;
    _statusLine.stringValue=_issue?L(@"连接异常",@"Connection issue"):[self text];
    _statusLine.toolTip=[self text];
    _linkBadge.stringValue=wireless?@"Wi-Fi":link==LinkWired?@"USB":pad?@"Sidecar":L(@"未连接",@"Offline");
    _linkBadge.textColor=pad?NSColor.systemTealColor:NSColor.secondaryLabelColor;
    NSString *size=geometryText();
    if(active&&_soloActive)size=[L(@"单屏  ·  ",@"iPad only  ·  ") stringByAppendingString:size];
    else if(size.length&&active)size=[L(@"虚拟屏  ·  ",@"Virtual  ·  ") stringByAppendingString:size];
    _modeLine.stringValue=_issue?:(size.length?size:solo?L(@"iPad 单屏",@"iPad only"):L(@"从菜单栏连接 iPad，支持 USB 和 Wi-Fi",@"Connect iPad via USB or Wi-Fi from the menu bar"));
    if(!size.length&&!_issue&&!solo&&_plan.paused)_modeLine.stringValue=L(@"开启高刷或重新插线恢复",@"Turn on high refresh or reattach the USB cable to resume");
    if(!pad&&[self waitingForPad])_modeLine.stringValue=L(@"保持 USB 连接，解锁后会自动开启高刷。",@"Leave USB connected. High refresh starts automatically after unlock.");
    _modeLine.toolTip=_modeLine.stringValue;
    if(pad&&!_issue&&!_waitingMirror&&ready){
        PanelSupport support=[self panelSupport];
        NSString *detail=panelDetail(support);
        _modeLine.toolTip=[_modeLine.stringValue stringByAppendingFormat:@"\n%@",detail];
        if(support!=PanelProMotion){
            _modeLine.stringValue=active&&[self hasFastMirror]?
                [L(@"虚拟屏 120 Hz  ·  ",@"Virtual 120 Hz  ·  ") stringByAppendingString:panelNote(support)]:panelNote(support);
            _statusLine.toolTip=detail;
        }
    }
    BOOL fresh=!testing&&_lastDisplay&&_lastDisplay==actual&&_sampleLink==link;
    BOOL valid=fresh&&((wired&&_seconds>0)||(wireless&&_metrics.seconds>0));
    BOOL rtt=fresh&&_metrics.rttCount>=2;
    _fpsCaption.stringValue=wireless?L(@"Mac 完整帧编码 · FPS",@"Mac full-frame encode · FPS"):L(@"iPad 显示 · FPS",@"iPad displayed · FPS");
    _displayFPS.stringValue=valid?[NSString stringWithFormat:@"%.1f",wireless?_metrics.encoded:_shown/_seconds]:@"—";
    _rttValue.stringValue=rtt?[NSString stringWithFormat:@"%.1f",_metrics.rtt]:@"—";
    [_displayFPS setAccessibilityLabel:[NSString stringWithFormat:@"%@  %@",_fpsCaption.stringValue,_displayFPS.stringValue]];
    [_rttValue setAccessibilityLabel:[NSString stringWithFormat:@"%@  %@",_rttCaption.stringValue,_rttValue.stringValue]];
    _rttValue.toolTip=_rttCaption.toolTip=L(@"随航视频链路报告的往返时间中位数。未包含从实际按键到屏幕亮起的全部耗时。",@"Median video link RTT. This excludes parts of the input-to-display path.");
    _displayFPS.toolTip=_fpsCaption.toolTip=wireless?
        L(@"Mac 端每秒编码的完整帧数。无线时无法确认 iPad 最终显示的帧数。",@"Complete frames encoded per second by the Mac. iPad display counts require USB."):
        L(@"iPad 接收端报告的平均显示帧率。",@"Average display rate reported by the iPad receiver.");
    _checkButton.title=testing?L(@"停止检测",@"Stop"):valid?L(@"重新检测",@"Test again"):L(@"检测帧率",@"Test FPS");
    _checkButton.enabled=testing||(ready&&actual&&(wired||(!solo&&wireless))&&!_locked&&!_plan.asleep);
    if(testing){
        [_timerBar startAnimation:nil];
        _hint.stringValue=L(@"正在检测帧率和往返时间…\n请保持随航画面可见。",@"Measuring FPS and round trip…\nKeep Sidecar visible.");
    }else{
        [_timerBar stopAnimation:nil];
        if(solo&&!wired)_hint.stringValue=L(@"请确认保留虚拟主屏，并保持 USB 连接。",@"Keep the virtual display and stay connected over USB.");
        else if(_probeIssue)_hint.stringValue=_probeIssue;
        else if(valid){
            NSString *detail=wireless?L(@"测 iPad 显示帧率需连接 USB。",@"iPad display FPS requires USB."):
                [NSString stringWithFormat:L(@"iPad 接收 %.1f FPS · 采样 %.1f 秒",@"Enqueued %.1f FPS · %.1f s"),_received/_seconds,_seconds];
            NSString *note=rtt?L(@"往返时间只反映传输链路。",@"Round trip covers only the video link."):L(@"本次未获得可靠的往返时间。",@"No reliable round-trip sample.");
            _hint.stringValue=[detail stringByAppendingFormat:@"\n%@",note];
        }
        else if(!_checkButton.enabled)_hint.stringValue=L(@"请先从菜单栏开启高刷，或连接随航扩展屏。",@"Turn on high refresh or connect an extended Sidecar display.");
        else _hint.stringValue=wireless?
            L(@"约 17 秒。本机读取编码与往返计数，无线无法测量 iPad 实际显示帧率。",@"About 17 s. Tests Mac encoding and video RTT. iPad display FPS requires USB."):
            L(@"约 20 秒。本机提取 USB 显示计数和视频往返时间，不保存日志。",@"About 20 s. USB display counts and video RTT are filtered locally. No logs saved.");
    }
    CGFloat hintHeight=MIN(61,ceil([_hint.cell cellSizeForBounds:NSMakeRect(0,0,287,120)].height)+2);
    _hint.frame=NSMakeRect(20,round(41-hintHeight/2),287,hintHeight);
    NSArray *available=scaleChoices(displays(NO));
    if(![_choices isEqual:available]){
        _choices=available;[_scales removeAllItems];
        [_scales addItemWithTitle:L(@"跟随随航",@"Match Sidecar")];
        for(NSString *choice in _choices)[_scales addItemWithTitle:
           [[choice stringByReplacingOccurrencesOfString:@"x" withString:@" × "] stringByAppendingString:@"  HiDPI"]];
    }
    NSString *custom=[scaleStore() stringForKey:scaleStoreKey(_choices)];
    NSUInteger index=custom?[_choices indexOfObject:custom]:NSNotFound;
    [_scales selectItemAtIndex:index==NSNotFound?0:(NSInteger)index+1];
    _scales.enabled=_choices.count && ready && !testing&&!solo;
    _iconSwitch.state=_hideIcon?NSControlStateValueOff:NSControlStateValueOn;
    _actionsButton.hidden=!_hideIcon;
    [_linkBadge setFrameOrigin:NSMakePoint(_hideIcon?362:397,NSMinY(_linkBadge.frame))];
    _mainSwitch.state=_ignoreMain?NSControlStateValueOff:NSControlStateValueOn;
    _mainSwitch.enabled=ready&&!solo;
    _lockSwitch.state=_disconnectOnLock?NSControlStateValueOn:NSControlStateValueOff;
    _lockSwitch.enabled=ready&&!_tryingPrimary&&!solo;
    _lockNote.stringValue=solo?L(@"iPad 是唯一屏幕时不会断开。",@"Paused while iPad is the only display."):
        _plan.enabled?L(@"仅限 USB 双屏高刷。解锁后自动重连。",@"USB high refresh with a monitor. Reconnects on unlock."):
        L(@"仅限 USB 双屏高刷。开启 USB 自动连接可在解锁后重连。",@"USB high refresh with a monitor. Enable USB auto-connect to resume.");
    _lockSwitch.toolTip=L(@"仅在有独立主屏时检查已配对 iPad 的锁屏状态。断开时窗口可能移位。",@"Checks the paired iPad’s lock status only with a separate monitor. Windows may move when Sidecar disconnects.");
    [_lockSwitch setAccessibilityHelp:_lockNote.stringValue];
    _positionSwitch.state=positionSyncEnabled(NSUserDefaults.standardUserDefaults)?NSControlStateValueOn:NSControlStateValueOff;
    _positionSwitch.enabled=ready&&!solo&&!_tryingPrimary;
    [self updateAdvancedButton:_displayWarning&&!solo];
    _mainNote.textColor=_displayWarning&&!solo?NSColor.systemOrangeColor:NSColor.secondaryLabelColor;
    _mainNote.stringValue=solo?L(@"单屏时暂停保护。",@"Paused while iPad is the only display."):
        _displayWarning?displayNotice(_displayWarning):
        _reviewBefore?L(@"正在复核主屏设置…",@"Rechecking main display settings…"):
        L(@"切换随航时尝试恢复主屏的分辨率、刷新率、HDR 和色彩描述文件。",@"Try to restore resolution, refresh rate, HDR and color profile when Sidecar connects or disconnects.");
    _soloSwitch.state=_allowSolo?NSControlStateValueOn:NSControlStateValueOff;
    _soloSwitch.enabled=ready&&!solo&&!_tryingPrimary&&(_allowSolo||_plan.enabled);
    _soloNote.stringValue=_tryingPrimary&&_primaryKept?
        L(@"已保留 120 Hz 虚拟主屏。可在「帧率」检测实际显示帧率。退出应用前请接回显示器。",@"120 Hz virtual display active. Use Test FPS to check iPad performance. Reconnect a monitor before quitting."):
        !_plan.enabled?L(@"请先在菜单栏打开「USB 自动连接」。单屏需要 Mac 已登录并解锁，且 iPad 已通过有线配对。",@"Turn on USB auto-connect in the menu bar first. Pair over USB and keep the Mac signed in and unlocked."):
        _allowSolo&&![[self soloPreferences] stringForKey:@"PairedSidecarID"].length?
        L(@"请先保留主屏，通过菜单栏用 USB 连接一次 iPad。",@"Keep the monitor connected and pair your iPad over USB first."):
        [self remembersPrimary]?
        L(@"已记住这台 iPad。下次通过 USB 进入单屏时会自动保留桌面。关闭单屏可清除记录。",@"This iPad is remembered for USB use. Turn off iPad only to require confirmation again."):
        L(@"首次使用时，请在 15 秒内确认保留 120 Hz 虚拟主屏。以后通过 USB 接入同一台 iPad 时自动保留。",@"Confirm the 120 Hz desktop within 15 seconds the first time. SideFlash remembers this iPad for future USB sessions.");
    _soloSwitch.toolTip=L(@"仅在 Mac 已登录并解锁时可用。首次使用请准备能接回的显示器。",@"Requires a signed-in, unlocked Mac. Keep a monitor ready for the first connection.");
    _keySwitch.state=_hotkey?NSControlStateValueOn:NSControlStateValueOff;
    SMAppServiceStatus st=SMAppService.mainAppService.status;
    _loginSwitch.state=st==SMAppServiceStatusEnabled?NSControlStateValueOn:NSControlStateValueOff;
    _loginSwitch.toolTip=st==SMAppServiceStatusRequiresApproval?L(@"在系统设置中允许登录项",@"Allow in System Settings"):nil;
}
- (void)clearMotion {
    [_motion orderOut:nil];[_motion close];_motion=nil;
}
- (void)cancelProbe {
    NSTask *job=_probe,*media=_media;_probe=nil;_media=nil;
    if(job||media){_metrics=(LinkResult){0};_seconds=0;_probeIssue=nil;_sampleLink=LinkUnknown;}
    if(job.running)[job terminate];
    if(media.running)[media terminate];
    [self clearMotion];[self refreshTools];
}
// Link negotiation can lag the IOKit attach event by several seconds.
// Observe it briefly and discard samples crossing a transport change.
- (void)checkTransport {
    BOOL trackingRoute=_route.to!=LinkUnknown;
    [self rememberTransport];
    if(_disconnectOnLock)[self syncLockWatch];
    if(trackingRoute&&!_route.to)[self drawState];
    if(_phase==Live&&_route.to&&!_waitingMirror&&!displays(NO))[self checkLivePad];
    if(_sampleLink!=LinkUnknown&&(_sampleLink!=[self panelTransport]||_lastDisplay!=motionDisplay())){
        _metrics=(LinkResult){0};_seconds=0;_sampleLink=LinkUnknown;_probeIssue=nil;
        [self cancelProbe];
    }
    if(_panel.visible)[self refreshTools];
    if(!_probe&&!_media&&--_linkTicks<=0){[_linkTimer invalidate];_linkTimer=nil;[self drawState];}
}
- (void)watchTransport {
    _linkTicks=14;
    if(_linkTimer.valid)return;
    __weak PadSwitch *owner=self;
    _linkTimer=[NSTimer timerWithTimeInterval:.5 repeats:YES block:^(NSTimer *t){[owner checkTransport];}];
    [NSRunLoop.mainRunLoop addTimer:_linkTimer forMode:NSRunLoopCommonModes];
}
- (void)completedMedia:(NSTask *)task result:(LinkResult)result {
    if(_media!=task)return;
    if(_lastDisplay!=motionDisplay()||_sampleLink!=[self panelTransport]){[self cancelProbe];return;}
    _media=nil;
    _metrics=result;
    if(_sampleLink==LinkWireless&&!_metrics.seconds)
        _probeIssue=L(@"未获得完整的编码计数。请停止其他视频会话后重试。",@"No clean sample. Stop other video sessions and retry.");
    if(!_probe)[self clearMotion];
    [self refreshTools];
}
- (void)beginMedia {
    CGDisplayModeRef m=CGDisplayCopyDisplayMode(_lastDisplay);
    if(!m)return;
    double hz=CGDisplayModeGetRefreshRate(m);
    CGDisplayModeRelease(m);
    NSPipe *pipe=NSPipe.pipe;
    NSTask *task=startMedia(pipe);_media=task;
    if(!task)return;
    __weak PadSwitch *owner=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        LinkResult result=readMedia(pipe.fileHandleForReading,hz);
        dispatch_async(dispatch_get_main_queue(),^{[owner completedMedia:task result:result];});
    });
}
- (void)completedProbe:(NSTask*)job data:(NSData*)data {
    if(_probe!=job)return;
    if(_sampleLink!=LinkWired||[self panelTransport]!=LinkWired||_lastDisplay!=motionDisplay()){[self cancelProbe];return;}
    _probe=nil;if(!_media)[self clearMotion];
    int seen=0,shown=0;
    double elapsed=0;
    NSString *out=[[NSString alloc]initWithData:data encoding:NSASCIIStringEncoding];
    if(job.terminationStatus==0 && _lastDisplay==motionDisplay() && out.length &&
       sscanf(out.UTF8String,"%d %d %lf",&seen,&shown,&elapsed)==3 &&
       isfinite(elapsed) && elapsed>=9 && elapsed<=27 && shown>0 && shown<=seen && seen<=150*elapsed){
        _received=seen;_shown=shown;_seconds=elapsed;
    }else{
        switch(job.terminationStatus){
            case 40:_probeIssue=L(@"此系统不支持读取 iPad 计数。",@"iPad counters are unavailable on this Mac.");break;
            case 41:_probeIssue=L(@"请解锁 iPad 并确认已信任这台 Mac。",@"Unlock your iPad and trust this Mac.");break;
            case 42:_probeIssue=L(@"需要一台通过 USB 使用随航的 iPad。",@"Connect one iPad over wired Sidecar.");break;
            default:_probeIssue=L(@"未读到完整的显示计数。请保持随航画面可见后重试。",@"No complete sample. Keep Sidecar visible and retry.");
        }
    }
    [self refreshTools];
}
- (NSURL *)probeURL {
    return [NSBundle.mainBundle.bundleURL URLByAppendingPathComponent:@"Contents/Helpers/FrameProbe"];
}
- (void)checkFrames:(id)sender {
    if(_probe||_media){[self cancelProbe];return;}
    [self refreshTools];
    if(!_checkButton.enabled||_page!=0)return;
    _seconds=0;_probeIssue=nil;_metrics=(LinkResult){0};
    _sampleLink=[self panelTransport];_lastDisplay=motionDisplay();
    _motion=startMotion(_lastDisplay);
    if(!_motion){_probeIssue=L(@"找不到可检测的随航桌面。",@"No eligible Sidecar display found.");[self refreshTools];return;}
    [self watchTransport];[self beginMedia];
    if(_sampleLink==LinkWireless){
        if(!_media){
            [self clearMotion];
            _probeIssue=L(@"无法读取 Mac 视频统计。",@"Mac video statistics unavailable.");
        }
        [self refreshTools];return;
    }
    NSTask *task=[NSTask new];
    task.executableURL=[self probeURL];
    NSPipe *pipe=NSPipe.pipe;
    task.standardInput=NSFileHandle.fileHandleWithNullDevice;
    task.standardError=NSFileHandle.fileHandleWithNullDevice;
    task.standardOutput=pipe;
    __weak PadSwitch *owner=self;
    task.terminationHandler=^(NSTask *ended){
        NSData *data=[pipe.fileHandleForReading readDataToEndOfFile];
        dispatch_async(dispatch_get_main_queue(),^{[owner completedProbe:ended data:data];});
    };
    _probe=task;
    if(![task launchAndReturnError:NULL]){
        _probe=nil;if(!_media)[self clearMotion];_probeIssue=L(@"无法启动帧率检测器。",@"Could not start the frame counter.");
    }else{
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,28*NSEC_PER_SEC),dispatch_get_main_queue(),^{
            if(task.running)[task terminate];
        });
    }
    [self refreshTools];
}
