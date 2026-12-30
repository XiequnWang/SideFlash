#include "Display.h"
#include "USBWatcher.h"
#include "StatusGlyph.h"
#include "Controls.h"
#include "Scale.h"
#include "PanelViews.h"
#include "PanelSupport.h"
#include "LinkMetrics.h"
#import "WiFiTarget.h"
#include "RoutePolicy.h"
#include "MainDisplay.h"
#include "SettingsWindow.h"
#import <Sparkle/Sparkle.h>
#include "DisplayNotice.h"

static NSString *const confirmedSoloKey=@"ConfirmedSoloSidecarID";
typedef NS_ENUM(NSInteger, Mode) { Off=0, Standard, Connect, Disconnect, ConnectWiFi, DisconnectWiFi };
typedef NS_ENUM(NSInteger, Phase) { Idle, Starting, Live, Stopping };
@interface PadSwitch : NSObject<NSApplicationDelegate,NSWindowDelegate,SPUUpdaterDelegate,SPUStandardUserDriverDelegate> {
    SPUStandardUpdaterController *_updates;
    NSButton *_checkUpdates;
    NSSwitch *_dailySwitch,*_installSwitch;
    NSTextField *_updateStatus,*_installNote;
    NSString *_newVersion;
    void (^_pendingUpdate)(void);
    NSTimer *_updateWait;
    BOOL _automaticInstall,_updateRestart,_updateCheckFailed;
    ScreenID _stableDesktop;
    BOOL _ignoreMain,_awaitingQuit;
    DisplayFields _displayWarning;
    MainDisplayState *_reviewBefore,*_reviewLast;
    NSUInteger _reviewChecks;
    MainDisplayState *_baseline,*_settled;
    DisplayFix _tried;
    double _deadline;
    NSTimer *_displayTimer;
    NSTimer *_glyphTimer;
    NSSwitch *_mainSwitch,*_positionSwitch;
    NSSwitch *_lockSwitch;
    NSTextField *_lockNote;
    BOOL _disconnectOnLock;
    NSTask *_lockWatch;
    uint64_t _watchCable,_lockReturn;
    ScreenID _watchSource;
    double _nextWatch;
    NSTextField *_mainNote;
    NSButton *_advancedButton;
    NSView *_advancedOptions;
    BOOL _advancedOpen;
    BOOL _hideIcon,_allowSolo,_soloActive;
    NSInteger _page;
    NSArray<NSView *> *_pages;
    NSSegmentedControl *_tabs;
    NSTextField *_linkBadge;
    NSSwitch *_soloSwitch;
    NSTextField *_soloNote;
    BOOL _tryingPrimary,_primaryKept;
    ScreenID _keptPad;
    uint64_t _keptCable;
    NSPanel *_confirmPanel;
    NSTimer *_confirmTimer;
    double _confirmDeadline;
    NSString *_confirmPair;
    uint64_t _autoCable,_handoverCable;
    NSString *_autoTarget;
    ScreenID _liveSource;
    int _issueCode;
    NSWindow *_panel;
    NSNumber *_requestedScreen;
    NSPopUpButton *_scales;
    NSArray<NSString *> *_choices;
    NSTextField *_statusLine,*_modeLine,*_displayFPS,*_rttValue,*_hint;
    NSButton *_checkButton;
    NSSwitch *_keySwitch,*_loginSwitch,*_iconSwitch;
    NSButton *_actionsButton;
    NSProgressIndicator *_timerBar;
    NSPanel *_motion;
    NSTask *_probe,*_media;
    LinkResult _metrics;
    LinkType _sampleLink;
    NSTextField *_fpsCaption,*_rttCaption;
    NSTimer *_linkTimer;
    int _linkTicks;
    ScreenID _lastDisplay;
    NSString *_probeIssue,*_requestedWiFi;
    int _received,_shown;
    double _seconds;
    EventHotKeyRef _hotkey;
    EventHandlerRef _keyHandler;
    ConnectionPolicy _plan;
    NSTask *_unlockProbe;
    unsigned _unlockWaits,_unknownReads;
    BOOL _locked,_followCable,_waitingMirror;
    NSString *_liveID;
    LinkType _liveLink;
    RouteChange _route;
    double _lostAt;
    NSTask *_repair;
    NSFileHandle *_repairControl;
    NSString *_wiredPad;
    uint64_t _wiredCable;
    NSTask *_unplug;
    NSFileHandle *_unplugControl;
    USBPadWatcher *_watcher;
    NSTimer *_fallback;
    __weak NSMenuItem *_trackingConnection;
}
- (void)launch:(Mode)mode;
- (void)advanceAuto:(int)reading;
- (BOOL)waitingForPad;
- (void)syncLockWatch;
- (void)endSession:(Mode)action;
- (void)usbUpdated;
- (void)checkLivePad;
- (LinkType)panelTransport;
- (PanelSupport)panelSupport;
- (BOOL)hasFastMirror;
- (void)rememberTransport;
- (void)cancelUnplug;
- (void)showTools:(id)sender;
- (NSMenu *)makeMenu;
- (void)presentMenu:(NSMenu *)menu at:(NSPoint)point inView:(NSView *)view;
- (void)refreshTools;
- (void)confirmPrimary;
- (NSUserDefaults *)soloPreferences;
- (NSString *)pairedPrimary;
- (BOOL)remembersPrimary;
- (void)prepareSoloFallback;
- (void)cancelProbe;
- (void)failure:(int)code;
- (NSString *)text;
- (void)drawState;
- (void)stopGlyphMotion;
- (void)stopThen:(Mode)next;
- (void)checkUpdates:(id)sender;
- (void)refreshUpdates;
- (void)buildUpdates:(NSView *)view;
- (BOOL)canRestartForUpdate;
@property(strong) NSStatusItem *item;
@property(strong) NSTask *worker;
@property(strong) NSFileHandle *control;
@property Phase phase;
@property Mode current,queued;
@property BOOL quitting;
@property(copy) NSString *issue;
@end
@implementation PadSwitch
#include "Updates.h"
#include "DisplayProtection.h"
#include "ToolsPanel.h"
#include "Handoff.h"
#include "LockWatch.h"
#include "Automation.h"
#include "Confirm.h"
#include "WiFiMenu.h"
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    _item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    NSStatusBarButton *b=_item.button;
    b.target=self;b.action=@selector(click:);
    [b sendActionOn:NSEventMaskLeftMouseUp|NSEventMaskRightMouseUp];
    b.title=@"";
    b.imagePosition=NSImageOnly;
    b.imageScaling=NSImageScaleNone;
    [NSWorkspace.sharedWorkspace.notificationCenter addObserver:self selector:@selector(motionPreferenceChanged:)
        name:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification object:nil];
    NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
    showEnglish=[prefs objectForKey:@"EnglishUI"]?[prefs boolForKey:@"EnglishUI"]:![NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"];
    _hideIcon=[prefs boolForKey:@"HideMenuBarIcon"];
    _item.visible=!_hideIcon;
    _ignoreMain=[prefs boolForKey:@"DisableMainProtection"];
    _allowSolo=primaryEnabled(prefs);
    _disconnectOnLock=[prefs boolForKey:@"DisconnectOnPadLock"];
    (void)currentTransport();
    if([NSUserDefaults.standardUserDefaults boolForKey:@"PanelShortcut"])[self registerPanelKey];
    [self setupAuto];
    [self setupUpdates];
    // Optional explicit launch action for scripts. Ordinary launches and
    // wake events never attempt a wireless connection.
    if([NSProcessInfo.processInfo.arguments containsObject:@"--enable-high-refresh"]){
        dispatch_async(dispatch_get_main_queue(),^{[self turnOnHighRefresh:nil];});
    }
    if([NSBundle.mainBundle.bundleIdentifier isEqual:@"local.sidecar.refreshswitch"] && ![prefs boolForKey:@"DidShowQuickStart"]){
        if(![prefs stringForKey:@"PairedSidecarID"].length){
            _page=3;
            dispatch_async(dispatch_get_main_queue(),^{[self showTools:nil];});
        }
        [prefs setBool:YES forKey:@"DidShowQuickStart"];
    }
}
- (BOOL)applicationShouldHandleReopen:(NSApplication*)app hasVisibleWindows:(BOOL)windows {
    if(_hideIcon&&!_probe&&!_media){
        if(_panel){_tabs.selectedSegment=1;[self selectPage:_tabs];}
        else _page=1;
    }
    [self showTools:nil];
    return NO;
}
- (PanelSupport)panelSupport {
    @try {return connectedPanel(sessionManager().connectedDevices);}
    @catch(id error){return PanelUnknown;}
}
- (BOOL)hasFastMirror {
    if(_phase!=Live||_waitingMirror)return NO;
    ScreenID source=motionDisplay();
    if(!source||!CGDisplayIsActive(source)||CGDisplayMirrorsDisplay(displays(NO))!=source)return NO;
    CGDisplayModeRef mode=CGDisplayCopyDisplayMode(source);
    if(!mode)return NO;
    BOOL fast=fabs(CGDisplayModeGetRefreshRate(mode)-120)<.5;
    CGDisplayModeRelease(mode);
    return fast;
}
- (BOOL)switchingTransport {
    // macOS can switch transport in place without losing the mirror.
    return _phase==Live&&(_waitingMirror||(_route.to&&_linkTimer.valid&&
        NSProcessInfo.processInfo.systemUptime-_route.edge<9));
}
- (NSString *)text {
    if(_unplug)return L(@"正在断开随航",@"Disconnecting Sidecar");
    if([self switchingTransport]){
        if(!_route.to)return L(@"正在确认随航连接",@"Checking Sidecar");
        return _route.to==LinkWired?L(@"正在切换到 USB",@"Switching to USB"):L(@"正在切换到 Wi-Fi",@"Switching to Wi-Fi");
    }
    if(_phase==Starting&&_current==Connect&&_tryingPrimary)return L(@"正在接入 iPad 单屏",@"Connecting iPad as the only display");
    if(_phase==Starting&&_current==Connect)return L(@"正在通过 USB 接入随航",@"Connecting via USB");
    if(_phase==Starting&&_current==ConnectWiFi)return L(@"正在通过 Wi-Fi 接入随航",@"Connecting via Wi-Fi");
    if(_phase==Starting&&(_current==Disconnect||_current==DisconnectWiFi))return L(@"正在断开随航",@"Disconnecting Sidecar");
    if(_phase==Starting)return L(@"正在开启高刷",@"Starting high refresh");
    if(_phase==Stopping)return L(@"正在恢复原显示布局",@"Restoring the display layout");
    if(_phase==Live&&![self hasFastMirror])return L(@"正在确认镜像",@"Checking mirror");
    if(_phase==Live&&_soloActive)return L(@"虚拟主屏 · 120 Hz",@"Virtual primary · 120 Hz");
    if(_phase==Live)return [self panelSupport]==PanelProMotion?L(@"高刷已开启",@"High refresh is on"):L(@"虚拟屏已开启",@"Virtual display active");
    if(_issue)return _issue;
    if(soleDisplay())return L(@"iPad 是唯一显示器",@"iPad is the only display");
    if(displays(NO))return L(@"原生随航 · 高刷已关闭",@"Native Sidecar · High refresh off");
    if(_plan.enabled&&_plan.paused)return L(@"已暂停自动接入",@"Auto-connect paused");
    if(_plan.enabled&&!_plan.cable)return L(@"等待 USB · 可手动连接 Wi-Fi",@"Waiting for USB · Wi-Fi available manually");
    if([self waitingForPad])return L(@"解锁 iPad 后自动连接",@"Unlock iPad to connect");
    if([self retryingUSB])return L(@"正在重试 USB 连接…",@"Retrying USB connection…");
    if(_plan.pending)return L(@"等待接入随航",@"Waiting for Sidecar");
    return L(@"高刷已关闭",@"High refresh is off");
}
- (BOOL)nativeDesktop { return displays(NO)!=0; }
- (StatusGlyph)glyph {
    if(_unplug)return GlyphBusy;
    if(_phase==Live)return ![self switchingTransport]&&[self hasFastMirror]?GlyphStandard:GlyphBusy;
    if(_phase!=Idle)return GlyphBusy;
    if(_issue)return GlyphError;
    if([self waitingForPad])return GlyphLocked;
    if([self nativeDesktop])return GlyphNative;
    if([self retryingUSB])return GlyphBusy;
    return GlyphOff;
}
- (BOOL)reduceMotion {
    return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
}
- (void)motionPreferenceChanged:(NSNotification *)note {
    if(!_quitting)[self drawState];
}
- (void)stopGlyphMotion {
    [_glyphTimer invalidate];_glyphTimer=nil;
}
- (void)showGlyph:(StatusGlyph)mark {
    NSStatusBarButton *button=_item.button;
    if(mark!=GlyphBusy||!button||_quitting||_locked||_plan.asleep||[self reduceMotion]){
        [self stopGlyphMotion];
        button.image=statusIcon(mark);
        return;
    }
    if(_glyphTimer.valid)return;
    // Display notifications may arrive in bursts. Keep a single continuous
    // animation clock, updating only the icon, even while the menu is open.
    button.image=statusImage(GlyphBusy,0);
    double start=CACurrentMediaTime();
    __weak PadSwitch *owner=self;
    _glyphTimer=[NSTimer timerWithTimeInterval:statusFrameDuration repeats:YES block:^(NSTimer *timer){
        PadSwitch *app=owner;
        if(!app||timer!=app->_glyphTimer){[timer invalidate];return;}
        NSUInteger frame=(NSUInteger)llround((CACurrentMediaTime()-start)/statusFrameDuration);
        app.item.button.image=statusImage(GlyphBusy,frame%StatusFrameCount);
    }];
    _glyphTimer.tolerance=.006;
    [NSRunLoop.mainRunLoop addTimer:_glyphTimer forMode:NSRunLoopCommonModes];
}
- (void)drawState {
    [self syncLockWatch];
    NSStatusBarButton *b=_item.button;
    [self refreshTools];
    [self updateTrackingConnection];
    if(!b||_hideIcon){[self stopGlyphMotion];return;}
    StatusGlyph mark=[self glyph];
    [self showGlyph:mark];
    NSString *description=[NSString stringWithFormat:@"SideFlash · %@",[self text]];
    if(displays(NO)){
        LinkType transport=[self panelTransport];
        if(transport!=LinkUnknown)description=[description stringByAppendingString:transport==LinkWireless?@" · Wi-Fi":@" · USB"];
        if(mark==GlyphStandard&&!_soloActive)description=[description stringByAppendingFormat:@"\n%@ · %@",L(@"虚拟屏",@"Virtual display"),geometryText()];
        description=[description stringByAppendingFormat:@"\n%@",panelNote([self panelSupport])];
    }
    b.toolTip=description;
    [b setAccessibilityLabel:description];
    [b setAccessibilityHelp:L(@"打开菜单以切换高刷或管理连接",@"Open display and connection options")];
}
- (void)click:(id)sender {
    // Mouse clicks and VoiceOver open the same menu without changing the display.
    [self drawState];
    [self menu];
}
- (void)toggle:(id)obj {
    if(_phase==Live){pauseConnection(&_plan);[self stopThen:Off];}
    else if(_phase==Idle)[self start:Standard];
}
- (void)turnOnHighRefresh:(id)sender {
    // Do not let a stale menu toggle a session that just auto-connected.
    if(_phase!=Idle||_unplug||soleDisplay())return;
    if([sender isKindOfClass:NSMenuItem.class]&&!displays(NO)&&!soleUSBPad())return;
    [self start:Standard];
}
- (void)turnOffHighRefresh:(id)sender {
    // A stale menu must never turn high refresh back on after a disconnect.
    if(_phase==Live&&!_tryingPrimary&&!soleDisplay())[self toggle:sender];
}
- (NSMenu *)makeMenu {
    NSMenu *menu=[[NSMenu alloc] initWithTitle:@"SideFlash"];
    menu.autoenablesItems=NO;
    BOOL live=(_phase==Live), ready=!_unplug&&(live||_phase==Idle);
    BOOL attached=displays(NO)!=0,solo=soleDisplay();
    BOOL wireless=attached&&([self panelTransport]==LinkWireless||!_plan.cable);
    BOOL offerWiFi=!attached&&!_plan.cable&&!live&&ready;
    BOOL offerUSB=!attached&&_plan.cable&&!live&&ready;
    PanelSupport panel=attached?[self panelSupport]:PanelUnknown;
    BOOL limited=attached&&panel==Panel60;
    if(!ready || _issue){
        NSString *label=_issue?L(@"连接异常",@"Connection issue"):(_phase==Stopping||_current==Disconnect?L(@"正在关闭…",@"Stopping…"):L(@"正在连接…",@"Connecting…"));
        if(_unplug)label=L(@"正在断开…",@"Disconnecting…");
        else if(_issue&&(_issueCode==USBTargetNotReady||(_issueCode>=45&&_issueCode<=49)))label=_issue;
        else if(_phase==Starting&&_current==ConnectWiFi)label=L(@"正在连接 Wi-Fi…",@"Connecting via Wi-Fi…");
        else if(_phase==Starting&&_current==DisconnectWiFi)label=L(@"正在断开…",@"Disconnecting…");
        NSMenuItem *status=[menu addItemWithTitle:label action:NULL keyEquivalent:@""];
        status.enabled=NO;
        status.toolTip=[self text];
    }
    NSString *enableTitle=limited?L(@"开启虚拟屏",@"Turn on virtual display"):L(@"开启高刷",@"Turn on high refresh");
    NSString *disableTitle=limited?L(@"关闭虚拟屏",@"Turn off virtual display"):L(@"关闭高刷",@"Turn off high refresh");
    NSMenuItem *power=[menu addItemWithTitle:live?disableTitle:enableTitle
        action:live?@selector(turnOffHighRefresh:):@selector(turnOnHighRefresh:) keyEquivalent:@""];
    power.target=self;power.enabled=ready&&!solo&&!_tryingPrimary;
    power.image=statusIcon(live?GlyphNative:GlyphStandard);
    power.toolTip=live?L(@"保留当前随航连接，移除虚拟屏。",@"Remove the virtual display and keep Sidecar connected."):
        solo?L(@"请先接回显示器。",@"Reconnect a monitor first."):
        L(@"通过 120 Hz 虚拟屏开启高刷，沿用现有随航连接。",@"Mirror a 120 Hz virtual display using the current Sidecar session.");
    if(live&&_tryingPrimary){
        power.title=limited?L(@"虚拟主屏 · 120 Hz",@"Virtual primary · 120 Hz"):L(@"iPad 单屏 · 120 Hz",@"iPad only · 120 Hz");
        power.image=statusIcon(GlyphStandard);
        power.toolTip=L(@"请先接回显示器，再关闭高刷。",@"Reconnect a monitor before turning off high refresh.");
    }
    if((offerWiFi||offerUSB)&&[menu indexOfItem:power]>0){
        [menu removeItem:power];[menu insertItem:power atIndex:0];
    }
    if(offerWiFi)[self configureWireless:power inMenu:menu];
    if(offerUSB){
        power.title=L(@"连接 iPad · USB",@"Connect iPad · USB");
        power.image=[NSImage imageWithSystemSymbolName:@"cable.connector" accessibilityDescription:@"USB"]?:power.image;
        power.toolTip=L(@"本次连接并开启高刷，保留自动连接设置。",@"Connect once with high refresh. Keep USB auto-connect unchanged.");
        power.action=@selector(connectUSB:);power.representedObject=@(_plan.cable);
        if([self waitingForPad])[self showUnlockHint:power];
        else if([self retryingUSB]){
            power.enabled=NO;power.title=[self text];power.toolTip=power.title;
            power.image=statusIcon(GlyphBusy);
        }
    }
    if(_waitingMirror){
        power.title=L(@"取消切换",@"Cancel switch");
        power.toolTip=[self text];
    }else if(live&&![self hasFastMirror]){
        power.title=L(@"正在确认镜像…",@"Checking mirror…");
        power.image=statusIcon(GlyphBusy);
        power.enabled=NO;
        power.toolTip=[self text];
    }
    if(attached&&ready&&!_waitingMirror&&panel!=PanelProMotion){
        NSMenuItem *note=[menu addItemWithTitle:panelNote(panel) action:NULL keyEquivalent:@""];
        note.enabled=NO;
        note.image=[NSImage imageWithSystemSymbolName:@"info.circle" accessibilityDescription:nil];
        note.toolTip=panelDetail(panel);
        power.toolTip=[power.toolTip stringByAppendingFormat:@"\n%@",note.toolTip];
    }
    [menu addItem:NSMenuItem.separatorItem];
    NSMenuItem *automatic=[menu addItemWithTitle:L(@"USB 自动连接",@"USB auto-connect") action:@selector(autoChoice:) keyEquivalent:@""];
    automatic.state=_plan.enabled?NSControlStateValueOn:NSControlStateValueOff;
    if(_plan.enabled&&_plan.paused)automatic.title=L(@"USB 自动连接 · 已暂停",@"USB auto-connect · Paused");
    automatic.enabled=ready;automatic.target=self;
    automatic.toolTip=_plan.enabled&&_plan.paused?L(@"已暂停。开启高刷或重新插线恢复。",@"Paused. Turn on high refresh or reconnect the cable to resume."):L(@"启动、插线或唤醒后自动连接 iPad 并开启高刷。",@"Connect on app launch, USB attach or wake with high refresh.");
    NSMenuItem *follow=[menu addItemWithTitle:L(@"自动切换 USB 和 Wi-Fi",@"Switch between USB and Wi-Fi") action:@selector(routePreference:) keyEquivalent:@""];
    follow.state=_followCable?NSControlStateValueOn:NSControlStateValueOff;
    follow.target=self;follow.enabled=ready&&!solo;
    follow.toolTip=_followCable?
        L(@"双屏高刷时，拔线尝试切到 Wi-Fi，插线优先使用 USB。",@"During high refresh, try Wi-Fi when unplugged and prefer USB when reconnected."):
        L(@"拔线断开已配对 iPad 的随航。仍可手动连接 Wi-Fi。",@"Unplug to disconnect the paired iPad. You can still connect manually over Wi-Fi.");
    if(attached&&!_waitingMirror){
        NSMenuItem *disconnect=[menu addItemWithTitle:_plan.enabled?L(@"断开并暂停",@"Disconnect & pause"):L(@"断开随航",@"Disconnect Sidecar") action:@selector(disconnect:) keyEquivalent:@""];
        disconnect.target=self;disconnect.enabled=ready&&!solo&&(wireless?!_plan.cable&&[self panelTransport]==LinkWireless:_plan.cable!=0);
        disconnect.toolTip=_plan.enabled?L(@"断开随航，暂停自动连接。开启高刷或重新插线恢复。",@"Disconnect and pause until high refresh is enabled or the cable is reconnected."):L(@"断开有线随航。",@"Disconnect wired Sidecar.");
        if(wireless)disconnect.toolTip=L(@"断开已配对 iPad 的无线随航。",@"Disconnect the paired iPad from wireless Sidecar.");
        if(!disconnect.enabled)disconnect.toolTip=L(@"请从系统控制中心管理此连接。",@"Manage this connection in Control Center.");
    }
    [menu addItem:NSMenuItem.separatorItem];
    NSMenuItem *tools=[menu addItemWithTitle:L(@"设置…",@"Settings…") action:@selector(showTools:) keyEquivalent:@","];
    tools.target=self;
    if(_updates){
        NSString *title=_newVersion? [NSString stringWithFormat:L(@"查看更新 · %@",@"View update · %@"),_newVersion]:
            L(@"检查更新…",@"Check for Updates…");
        NSMenuItem *update=[menu addItemWithTitle:title action:@selector(checkUpdates:) keyEquivalent:@""];
        update.target=self;update.enabled=_updates.updater.canCheckForUpdates&&!_pendingUpdate;
        if(_pendingUpdate)update.title=L(@"更新待安装",@"Update pending");
    }
    NSMenuItem *quit=[menu addItemWithTitle:L(@"退出",@"Quit") action:@selector(terminate:) keyEquivalent:@"q"];
    quit.target=NSApp;
    quit.toolTip=_tryingPrimary?L(@"退出会关闭唯一的虚拟主屏。请先接回显示器。",@"Quitting releases the only display. Reconnect a monitor first."):L(@"退出 SideFlash，停止自动连接。",@"Quit and stop automatic connections.");
    return menu;
}
- (void)showUnlockHint:(NSMenuItem *)item {
    item.enabled=NO;
    item.title=[self text];
    item.toolTip=L(@"保持 USB 连接，解锁后会自动开启高刷。",@"Leave USB connected. High refresh starts automatically after unlock.");
    item.image=[NSImage imageWithSystemSymbolName:@"lock" accessibilityDescription:nil];
    [item setAccessibilityLabel:item.title];
}
- (void)updateTrackingConnection {
    NSMenuItem *item=_trackingConnection;
    if(!item)return;
    if([self waitingForPad]&&!displays(NO)){[self showUnlockHint:item];return;}
    if(_phase==Idle&&item.enabled&&!_unplug&&![self retryingUSB])return;
    // Keep the original menu row inert when the state changes underneath
    // the pointer. Never turn a pending Connect click into a disconnect.
    item.enabled=NO;
    item.title=[self text];
    item.image=statusIcon([self glyph]);
    item.toolTip=item.title;
    [item setAccessibilityLabel:item.title];
}
- (void)presentMenu:(NSMenu *)menu at:(NSPoint)point inView:(NSView *)view {
    NSMenuItem *first=menu.itemArray.firstObject;
    if(sel_isEqual(first.action,@selector(connectUSB:))||sel_isEqual(first.action,@selector(connectWireless:))||
       (_phase==Starting&&!first.action))_trackingConnection=first;
    @try {
        [menu popUpMenuPositioningItem:nil atLocation:point inView:view];
    } @finally {
        _trackingConnection=nil;
    }
}
- (void)menu {
    NSMenu *menu=[self makeMenu];
    NSStatusBarButton *button=_item.button;
    // The button is inset within the status-bar window, especially on
    // displays with extra menu-bar height. Anchor to the full window.
    NSRect bar=button.window.frame;
    NSRect visible=(button.window.screen?:NSScreen.mainScreen).visibleFrame;
    CGFloat width=menu.size.width;
    CGFloat x=round(NSMidX(bar)-width/2);
    CGFloat inset=6;
    x=MAX(NSMinX(visible)+inset,MIN(x,NSMaxX(visible)-width-inset));
    // AppKit places the menu background a few points above its anchor.
    NSPoint origin=NSMakePoint(x,NSMinY(bar)-10);
    [button highlight:YES];
    @try {
        [self presentMenu:menu at:origin inView:nil];
    } @finally {
        [button highlight:NO];
    }
}
- (void)failure:(int)code {
    _issueCode=code;
    switch(code){
        case 30:_issue=L(@"当前系统不支持自动接入，请手动连接随航",@"Connect manually. Auto-connect is unavailable.");break;
        case 45:_issue=L(@"请先退出 iPhone 镜像或停止隔空播放",@"Stop iPhone Mirroring or AirPlay first");break;
        case 46:_issue=L(@"请从菜单选择 iPad 或通过 USB 配对",@"Choose an iPad or pair one over USB");break;
        case 47:_issue=L(@"未发现 iPad，请解锁并靠近 Mac",@"Unlock the iPad and move it closer");break;
        case 48:_issue=L(@"无线连接失败，请检查 Wi-Fi、蓝牙和接力",@"Check Wi-Fi, Bluetooth and Handoff");break;
        case 49:_issue=L(@"随航连接已变化，请检查显示器设置",@"Sidecar changed. Check Displays settings");break;
        case 31:_issue=L(@"请用 USB 连接一台 iPad",@"Connect one iPad via USB.");break;
        case 32:_issue=L(@"请确认连接的是原来的有线 iPad",@"Check that the original iPad is connected.");break;
        case 33:_issue=L(@"请解锁并信任这台 Mac，再开启高刷",@"Unlock the iPad, trust your Mac and retry.");break;
        case 34:_issue=L(@"未接入随航，请检查 iPad 后重试",@"Check your iPad and try again.");break;
        case USBTargetNotReady:_issue=L(@"随航未能通过 USB 找到 iPad",@"Sidecar couldn’t find the iPad over USB");break;
        case 35:_issue=nil;break;
        case 38:_issue=L(@"虚拟主屏已释放，请接回显示器",@"Virtual display released. Reconnect a monitor.");break;
        case 37:_issue=L(@"请检查单屏设置、USB 配对和解锁状态",@"Check iPad-only settings, pairing and unlock status.");break;
        case 36:_issue=L(@"请从系统显示器设置中断开随航",@"Disconnect Sidecar in Displays settings.");break;
        case 1:_issue=L(@"请先将 iPad 接入随航，再选择高刷模式",@"Connect Sidecar before selecting a mode.");break;
        case 2:_issue=L(@"请先将 iPad 设为扩展显示器",@"Use the iPad as an extended display.");break;
        case 10:case 11:case 12:case 13:_issue=L(@"虚拟屏不可用，请使用原生随航",@"Virtual screen unavailable. Use native Sidecar.");break;
        case 17:_issue=L(@"无法匹配缩放，请恢复随航默认分辨率",@"Restore the default iPad display scaling.");break;
        case 14:_issue=L(@"无法保持原屏幕位置，已停止高刷",@"High refresh stopped to preserve the layout.");break;
        case 15:_issue=nil;break;
        default:_issue=[NSString stringWithFormat:L(@"高刷未能启动，请检查随航连接（%d）",@"Check your Sidecar connection (error %d)"),code];
    }
}
- (void)workerExited:(NSTask *)job {
    // A quit request can itself occupy the main dispatch queue. Allow the
    // termination run loop to deliver the worker reply without that queue.
    [self performSelectorOnMainThread:@selector(finished:) withObject:job waitUntilDone:NO
        modes:@[NSDefaultRunLoopMode,NSEventTrackingRunLoopMode,NSModalPanelRunLoopMode]];
}
- (void)finished:(NSTask*)job {
    if(job!=_worker)return;
    if(job.terminationStatus==15)[self prepareSoloFallback];
    _liveSource=0;
    [self forgetChange];_liveID=nil;_liveLink=LinkUnknown;
    [self closeConfirmation];
    Mode was=_current;
    _worker=nil;[_control closeFile];_control=nil;
    _phase=Idle;_current=Off;
    Mode next=_queued;_queued=Off;
    int rc=job.terminationStatus;
    if(rc==15){
        [self usbUpdated];
        if(!_handoverCable)lostConnection(&_plan);
    }
    NSTimeInterval retryDelay=0;
    if(was==Connect){
        if(!_quitting&&(rc!=USBTargetNotReady||_autoTarget))
            retryDelay=scheduleUSBRetry(&_plan,rc,_autoCable);
        _autoCable=0;
    }
    if(rc&&!retryDelay)[self failure:rc];
    if(was==ConnectWiFi&&!rc&&!_plan.asleep&&!_locked&&!_quitting){
        _soloActive=soleDisplay();
        if(!_soloActive&&displays(NO)&&!_plan.cable&&unlockedConsole())next=Standard;
        else if(!displays(NO))[self failure:48];
    }else if(was==Connect&&!rc&&!_plan.asleep&&!_locked&&_plan.cable){
        _soloActive=soleDisplay();
        next=(_tryingPrimary||_soloActive)?Off:Standard;
        _plan.pending=false;
    }else if(was==Connect&&!rc)planStart(&_plan);
    if(_tryingPrimary){
        // Either the mirror helper or AppKit can see the returning monitor
        // first. A confirmed primary may hand back to the same *live* session.
        BOOL returning=_primaryKept&&was==Standard&&(rc==38||rc==0)&&!_quitting;
        _tryingPrimary=NO;_primaryKept=NO;
        _soloActive=soleDisplay();
        if(rc==38&&displays(NO))_issue=nil;
        if(returning&&_keptPad&&_keptCable)
            [self performSelector:@selector(resumeDesktop) withObject:nil afterDelay:1.0];
        else [self forgetPrimary];
    }
    BOOL afterLock=was==Disconnect&&_lockReturn;
    if(afterLock)[self finishLockDisconnect:rc];
    else if(was==Disconnect||was==DisconnectWiFi)pauseConnection(&_plan);
    [self drawState];
    if(_handoverCable&&!_quitting)
        [self performSelector:@selector(recoverAfterMonitorLoss) withObject:nil afterDelay:1.0];
    if(_quitting){_awaitingQuit=YES;[self settleDisplay];return;}
    if(next!=Off && !rc)[self launch:next continuing:YES];
    else {
        [self settleDisplay];
        [self scheduleAuto:retryDelay>0?retryDelay:(afterLock?.45:1.5)];
    }
}
- (void)connectUSB:(NSMenuItem *)sender {
    if(!sender.enabled||_phase!=Idle||[self waitingForPad]||[self retryingUSB]||displays(NO)||
       !_plan.cable||_plan.cable!=[sender.representedObject unsignedLongLongValue]||
       soleUSBPad()!=_plan.cable||_worker||_locked||_plan.asleep||_quitting||!unlockedConsole())return;
    userConnect(&_plan);
    [self launch:Connect];
}
- (void)start:(Mode)mode {
    if(_phase!=Idle || _worker || _quitting||_locked||_plan.asleep||!unlockedConsole())return;
    userConnect(&_plan);
    _plan.cable=soleUSBPad();
    if(!displays(NO)){
        if(!_plan.cable){
            if(noUSBPad()){[self launch:ConnectWiFi];return;}
            [self failure:31];[self drawState];return;
        }
        [self launch:Connect];
    }else [self launch:mode];
}
- (void)launch:(Mode)mode { [self launch:mode continuing:NO]; }
- (void)launch:(Mode)mode continuing:(BOOL)continuation {
    if(_phase!=Idle||_worker||_quitting||_updateRestart)return;
    [self cancelUnlockCheck];
    [self forgetPrimary];
    if(soleDisplay()&&mode!=Connect){[self cancelProtection];[self drawState];return;}
    BOOL primaryRequest=mode==Connect&&!displays(NO)&&!otherDesktop(0);
    if(primaryRequest&&(!_allowSolo||!_plan.enabled)){[self failure:37];[self drawState];return;}
    [self cancelProbe];_metrics=(LinkResult){0};_sampleLink=LinkUnknown;_seconds=0;_probeIssue=nil;
    _issue=nil;
    _tryingPrimary=primaryRequest;_primaryKept=NO;
    [self protectChange:continuation];
    _current=mode; _phase=Starting;
    [self drawState];
    NSTask *job=[NSTask new];
    job.executableURL=[NSBundle.mainBundle.bundleURL URLByAppendingPathComponent:@"Contents/Helpers/PadDriver"];
    NSString *arg=mode==Connect?(_tryingPrimary?@"connect-primary":@"connect-usb"):mode==Disconnect?@"disconnect-usb":@"standard";
    if(mode==ConnectWiFi)arg=@"connect-wifi";
    if(mode==DisconnectWiFi)arg=@"disconnect-wifi";
    job.arguments=@[arg];
    if(mode==Connect&&!_tryingPrimary&&_autoCable&&_autoTarget&&_plan.retries){
        job.arguments=@[@"retry-usb",@(_autoCable).stringValue];
        NSMutableDictionary *env=NSProcessInfo.processInfo.environment.mutableCopy;
        env[wirelessSelection]=_autoTarget;job.environment=env;
    }
    if(mode==Standard){
        NSMutableDictionary *env=NSProcessInfo.processInfo.environment.mutableCopy;
        [env removeObjectForKey:nativeHDRKey];
        if(continuation&&_baseline&&!_ignoreMain&&!_locked&&!_plan.asleep&&
           NSProcessInfo.processInfo.systemUptime<_deadline&&![self adjustingDisplays]){
            NSString *stamp=nativeCorrection(_baseline,[self readMainDisplay],displays(NO));
            if(stamp)env[nativeHDRKey]=stamp;
        }
        job.environment=env;
    }
    if(mode==ConnectWiFi){
        NSMutableDictionary *environment=NSProcessInfo.processInfo.environment.mutableCopy;
        if(_requestedWiFi)environment[wirelessSelection]=_requestedWiFi;
        else [environment removeObjectForKey:wirelessSelection];
        job.environment=environment;
    }
    NSPipe *lifetime=NSPipe.pipe, *ready=NSPipe.pipe;
    job.standardInput=lifetime;
    job.standardOutput=ready;
    job.standardError=NSFileHandle.fileHandleWithNullDevice;
    _control=lifetime.fileHandleForWriting;
    _worker=job;
    __weak PadSwitch *weak=self;
    job.terminationHandler=^(NSTask *t) {
        [weak workerExited:t];
    };
    if(![job launchAndReturnError:NULL]){
        _worker=nil;_phase=Idle;_current=Off;_tryingPrimary=NO;
        [_control closeFile];_control=nil;
        [self failure:16];[self settleDisplay];[self drawState];return;
    }
    if((mode==Connect&&!_tryingPrimary)||mode==Disconnect||mode==ConnectWiFi||mode==DisconnectWiFi)return;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        FILE *events=fdopen(dup(ready.fileHandleForReading.fileDescriptor),"r");
        if(!events)return;
        char line[24];
        while(fgets(line,sizeof(line),events)){
            BOOL lost=!strcmp(line,"LOST\n");
            BOOL promoted=!strcmp(line,"PRIMARY\n");
            if(!lost&&!promoted&&strcmp(line,"READY\n"))continue;
            dispatch_async(dispatch_get_main_queue(),^{
                PadSwitch *owner=weak;
                if(!owner||owner.worker!=job||owner.quitting)return;
                if(promoted){[owner acceptPromotedMirror];return;}
                if(lost){[owner lostMirror];return;}
                if(owner.phase!=Starting)return;
                owner->_plan.pending=false;owner->_plan.wakeWindow=false;owner->_plan.retries=0;
                if(owner->_tryingPrimary){
                    owner->_soloActive=YES;owner->_autoCable=0;owner.current=Standard;
                }else owner->_soloActive=NO;
                owner.phase=Live;[owner rememberTransport];[owner watchTransport];
                [owner settleDisplay];[owner drawState];[owner screensChanged:nil];
                if(owner->_tryingPrimary)[owner confirmPrimary];
            });
        }
        fclose(events);
    });
}
- (void)stopThen:(Mode)mode {
    if(_phase==Live)[self protectChange:NO];
    [self closeConfirmation];
    [self cancelProbe];_metrics=(LinkResult){0};_sampleLink=LinkUnknown;_seconds=0;_probeIssue=nil;
    [self forgetChange];_liveID=nil;_liveLink=LinkUnknown;
    _queued=mode;_phase=Stopping;[self drawState];
    [_control closeFile];_control=nil;
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)app {
    if(_updateRestart){
        _updateRestart=NO;
        if(![self canRestartForUpdate])return NSTerminateCancel;
        if(_plan.cable&&_plan.paused){
            [NSUserDefaults.standardUserDefaults setObject:@[@(_plan.cable),NSDate.date] forKey:@"PauseDuringUpdate"];
        }
    }
    [self clearPendingUpdate];
    [self stopGlyphMotion];
    _quitting=YES;[self stopLockWatch];[self cancelUnlockCheck];[self cancelUnplug];[self forgetChange];[_linkTimer invalidate];[_fallback invalidate];[self cancelProbe];
    if(_hotkey)UnregisterEventHotKey(_hotkey);
    if(_keyHandler)RemoveEventHandler(_keyHandler);
    [NSObject cancelPreviousPerformRequestsWithTarget:self];
    if(!_worker){[self cancelProtection];return NSTerminateNow;}
    [self stopThen:Off];
    return NSTerminateLater;
}
@end
int main(void){@autoreleasepool{
    signal(SIGPIPE,SIG_IGN);
    NSApplication *a=NSApplication.sharedApplication;
    [a setActivationPolicy:NSApplicationActivationPolicyAccessory];
    __attribute__((objc_precise_lifetime)) PadSwitch *delegate=[PadSwitch new];a.delegate=delegate;
    [a run];
    (void)delegate;
    return 0;
}}
