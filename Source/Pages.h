// Keep the everyday FPS panel small. Anchor the tab strip when resizing.
- (void)buildTools {
    _panel.title=@"SideFlash";
    NSView *body=[[NSView alloc]initWithFrame:_panel.contentView.bounds];
    _panel.contentView=body;
    CGFloat offset=NSHeight(body.bounds)-568;
    NSImageView *icon=[NSImageView imageViewWithImage:NSApp.applicationIconImage];
    icon.frame=NSMakeRect(17,496+offset,57,57);[body addSubview:icon];
    _statusLine=labelIn(body,NSMakeRect(83,523+offset,323,23),@"",16,NSFontWeightSemibold,NSColor.labelColor);
    _modeLine=labelIn(body,NSMakeRect(83,502+offset,411,18),@"",12,NSFontWeightRegular,NSColor.secondaryLabelColor);
    _linkBadge=labelIn(body,NSMakeRect(397,524+offset,102,20),@"",12,NSFontWeightSemibold,NSColor.systemTealColor);
    _linkBadge.alignment=NSTextAlignmentRight;
    NSString *actions=L(@"随航菜单",@"SideFlash menu");
    _actionsButton=[NSButton buttonWithImage:[NSImage imageWithSystemSymbolName:@"ellipsis.circle" accessibilityDescription:actions] target:self action:@selector(showActions:)];
    _actionsButton.bordered=NO;_actionsButton.toolTip=actions;
    _actionsButton.frame=NSMakeRect(473,521+offset,29,27);[body addSubview:_actionsButton];
    _tabs=[NSSegmentedControl segmentedControlWithLabels:@[L(@"帧率",@"FPS"),L(@"设置",@"Settings"),L(@"更新",@"Updates"),L(@"使用指南",@"Quick start")]
        trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(selectPage:)];
    _tabs.frame=NSMakeRect(20,452+offset,484,32);_tabs.segmentDistribution=NSSegmentDistributionFillEqually;
    _tabs.selectedSegment=_page;[body addSubview:_tabs];
    NSMutableArray *views=[NSMutableArray array];
    for(int i=0;i<4;i++){
        CGFloat height=i==0?212:i==1?450:i==2?296:427;
        NSView *page=[[NSView alloc]initWithFrame:NSMakeRect(22,440+offset-height,480,height)];
        page.hidden=i!=_page;
        [body addSubview:page];[views addObject:page];
    }
    _pages=views;
    [self buildMeter:_pages[0]];
    [self buildOptions:_pages[1]];[self buildUpdates:_pages[2]];[self buildGuide:_pages[3]];
    for(NSView *child in body.subviews)child.autoresizingMask=NSViewMinYMargin;
    [self fitPage];
    [self refreshTools];
}
- (void)fitPage {
    CGFloat h=141+NSHeight(_pages[_page].frame);
    NSRect rect=_panel.frame;
    CGFloat delta=h-NSHeight(_panel.contentView.bounds);
    if(fabs(delta)<.1)return;
    rect.origin.y-=delta;rect.size.height+=delta;
    NSScreen *screen=_panel.screen;
    if(screen)rect=settingsFrame(rect,screen.visibleFrame,NO);
    [_panel setFrame:rect display:YES animate:NO];
}
- (void)selectPage:(NSSegmentedControl *)control {
    NSInteger index=control.selectedSegment;
    if(index<0||index>=(NSInteger)_pages.count)return;
    if(index!=_page)[self cancelProbe];
    _page=index;
    if(index==1)[self recheckDisplayNotice];
    for(NSInteger i=0;i<(NSInteger)_pages.count;i++)_pages[i].hidden=(i!=index);
    [self fitPage];
    [_panel makeFirstResponder:nil];
    [self refreshTools];
}
- (void)beginUsing:(id)sender {
    _tabs.selectedSegment=0;[self selectPage:_tabs];
}
- (void)buildGuide:(NSView *)v {
    NSImageView *art=[NSImageView imageViewWithImage:guideArt()];
    art.frame=NSMakeRect(0,330,480,92);[v addSubview:art];
    labelIn(v,NSMakeRect(21,377,306,28),@"SideFlash",20,NSFontWeightSemibold,NSColor.whiteColor);
    labelIn(v,NSMakeRect(21,352,300,21),L(@"iPad 高刷副屏 · 单屏模式",@"High refresh · iPad only"),13,NSFontWeightRegular,NSColor.whiteColor);
    tip(v,285,@"ipad.landscape",L(@"连接 iPad",@"Connect iPad"),
        L(@"解锁 iPad，从菜单栏选择 USB 或 Wi-Fi。关闭自动切换后，拔线会断开随航，仍可手动连接 Wi-Fi。",@"Unlock iPad and connect from the menu bar. With switching off, unplugging ends Sidecar. You can still choose Wi-Fi manually."));
    tip(v,202,@"chevron.forward.2",L(@"菜单栏图标",@"Menu bar icons"),
        L(@"单箭头表示原生随航，双箭头表示 120 Hz 虚拟屏。小锁表示等待解锁，三点表示正在切换。iPad 需支持 ProMotion 才能显示超过 60 FPS。",@"One arrow means native Sidecar, two mean a 120 Hz virtual display. A lock means waiting for unlock. Dots mean switching. Above 60 FPS requires ProMotion."));
    tip(v,119,@"macmini",L(@"只用 iPad 当屏幕",@"Use iPad as your only display"),
        L(@"先接着主屏完成 USB 配对。开启「USB 自动连接」，在「设置 → iPad 单屏」点问号查看步骤。Mac 需已登录并解锁。",@"Pair over USB with a monitor attached. Turn on USB auto-connect. Click the question mark next to iPad only in Settings."));
    divider(v,58);
    NSPopUpButton *lang=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(3,13,134,30) pullsDown:NO];
    [lang addItemsWithTitles:@[@"简体中文",@"English"]];[lang selectItemAtIndex:showEnglish?1:0];
    [lang setAccessibilityLabel:L(@"语言",@"Language")];lang.target=self;lang.action=@selector(languageChange:);[v addSubview:lang];
    NSButton *go=actionButton(v,NSMakeRect(302,7,180,41),L(@"查看帧率",@"View FPS"),self,@selector(beginUsing:));
    go.bezelColor=NSColor.controlAccentColor;
}
- (void)buildMeter:(NSView *)v {
    NSColor *text=NSColor.labelColor,*dim=NSColor.secondaryLabelColor;
    NSView *card=surface(v,NSMakeRect(0,11,480,196));
    _fpsCaption=labelIn(card,NSMakeRect(21,154,203,20),@"",13,NSFontWeightMedium,dim);
    _rttCaption=labelIn(card,NSMakeRect(261,154,197,20),L(@"往返延迟 · ms",@"Round trip · ms"),13,NSFontWeightMedium,dim);
    _displayFPS=labelIn(card,NSMakeRect(19,97,198,56),@"—",38,NSFontWeightSemibold,text);
    _rttValue=labelIn(card,NSMakeRect(259,97,198,56),@"—",38,NSFontWeightSemibold,text);
    _displayFPS.font=_rttValue.font=[NSFont monospacedDigitSystemFontOfSize:38 weight:NSFontWeightSemibold];
    _displayFPS.textColor=NSColor.controlAccentColor;
    NSBox *column=[[NSBox alloc] initWithFrame:NSMakeRect(238,106,1,66)];
    column.boxType=NSBoxSeparator;[card addSubview:column];
    _timerBar=[[NSProgressIndicator alloc]initWithFrame:NSMakeRect(20,84,437,7)];
    _timerBar.style=NSProgressIndicatorStyleBar;_timerBar.indeterminate=YES;
    _timerBar.controlSize=NSControlSizeSmall;_timerBar.displayedWhenStopped=NO;[card addSubview:_timerBar];
    _hint=paragraph(card,NSMakeRect(20,11,287,61),@"");
    _checkButton=actionButton(card,NSMakeRect(318,21,141,39),@"",self,@selector(checkFrames:));
    _checkButton.bezelColor=NSColor.controlAccentColor;
}
- (void)layoutAdvanced {
    _advancedButton.image=[NSImage imageWithSystemSymbolName:_advancedOpen?@"chevron.down":@"chevron.right" accessibilityDescription:nil];
    [_advancedButton setAccessibilityExpanded:_advancedOpen];
    BOOL hidden=!_advancedOpen;
    if(_advancedOptions.hidden==hidden)return;
    // Keep the tab strip and the disclosure button fixed while the page
    // grows downwards. fitPage also keeps the window on the current screen.
    NSView *page=_advancedOptions.superview;
    NSRect frame=page.frame;
    CGFloat delta=NSHeight(_advancedOptions.frame)*(_advancedOpen?1:-1);
    frame.origin.y-=delta;frame.size.height+=delta;
    page.frame=frame;
    _advancedOptions.hidden=hidden;
}
- (void)toggleAdvanced:(id)sender {
    _advancedOpen=!_advancedOpen;
    [self layoutAdvanced];
    [self fitPage];
    if(_advancedOpen)[self recheckDisplayNotice];
    [self refreshTools];
}
- (void)updateAdvancedButton:(BOOL)warning {
    BOOL notify=warning&&!_advancedOpen;
    NSString *title=notify?L(@"高级设置  ·  请检查主屏",@"Advanced  ·  Check main display"):L(@"高级设置",@"Advanced");
    // The downward chevron is wider. Keep the label aligned in both states.
    _advancedButton.title=[(_advancedOpen?@" " : @"  ") stringByAppendingString:title];
    _advancedButton.contentTintColor=notify?NSColor.systemOrangeColor:NSColor.labelColor;
    [_advancedButton setAccessibilityLabel:title];
    [_advancedButton setAccessibilityHelp:_advancedOpen?L(@"收起高级设置",@"Hide advanced settings"):L(@"展开高级设置",@"Show advanced settings")];
}
- (void)buildOptions:(NSView *)v {
    NSColor *text=NSColor.labelColor;
    NSView *basic=[[NSView alloc] initWithFrame:v.bounds];
    basic.autoresizingMask=NSViewMinYMargin;
    [v addSubview:basic];
    NSView *modes=surface(basic,NSMakeRect(0,244,480,201));
    NSString *scale=L(@"高刷缩放",@"Display scaling");
    labelIn(modes,NSMakeRect(21,162,194,20),scale,13,NSFontWeightMedium,text);
    _scales=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(238,158,220,29) pullsDown:NO];
    [_scales setAccessibilityLabel:scale];_scales.target=self;_scales.action=@selector(scaleChange:);
    _scales.toolTip=L(@"更改缩放时会短暂重建虚拟屏，随航保持连接。",@"Changing size briefly rebuilds the virtual display.");
    [modes addSubview:_scales];_choices=nil;divider(modes,147);
    NSString *lockTitle=L(@"iPad 锁屏时断开随航",@"Disconnect when iPad locks");
    labelIn(modes,NSMakeRect(21,114,355,20),lockTitle,13,NSFontWeightSemibold,text);
    _lockSwitch=switchIn(modes,113,lockTitle,self,@selector(lockChoice:));
    _lockNote=labelIn(modes,NSMakeRect(21,91,435,19),@"",12.5,NSFontWeightRegular,NSColor.secondaryLabelColor);
    divider(modes,83);
    NSString *solo=L(@"iPad 单屏",@"iPad only");
    NSTextField *soloTitle=labelIn(modes,NSMakeRect(21,51,208,20),solo,13,NSFontWeightSemibold,text);
    CGFloat titleWidth=ceil([solo sizeWithAttributes:@{NSFontAttributeName:soloTitle.font}].width);
    [soloTitle setFrameSize:NSMakeSize(titleWidth+10,20)];
    NSButton *help=[NSButton buttonWithTitle:@"" target:self action:@selector(soloHelp:)];
    help.bezelStyle=NSBezelStyleHelpButton;
    help.toolTip=L(@"如何使用 iPad 单屏",@"How to use iPad only");
    [help setAccessibilityLabel:help.toolTip];[help sizeToFit];
    [help setFrameOrigin:NSMakePoint(NSMaxX(soloTitle.frame),61-NSHeight(help.frame)/2)];
    [modes addSubview:help];
    _soloSwitch=switchIn(modes,50,solo,self,@selector(soloChange:));
    _soloNote=paragraph(modes,NSMakeRect(21,5,435,42),@"");
    NSView *prefs=surface(basic,NSMakeRect(0,55,480,176));
    NSString *iconTitle=L(@"在菜单栏显示图标",@"Show in menu bar");
    labelIn(prefs,NSMakeRect(21,142,350,20),iconTitle,13,NSFontWeightRegular,text);
    _iconSwitch=switchIn(prefs,141,iconTitle,self,@selector(iconChange:));
    _iconSwitch.toolTip=L(@"隐藏后，重新打开 SideFlash 即可找回设置。",@"Reopen SideFlash to access settings when the icon is hidden.");
    divider(prefs,131);
    NSString *login=L(@"登录时启动",@"Launch at login");
    labelIn(prefs,NSMakeRect(21,101,305,20),login,13,NSFontWeightRegular,text);
    _loginSwitch=switchIn(prefs,100,login,self,@selector(loginChange:));
    divider(prefs,90);
    NSString *shortcut=L(@"快捷键打开此窗口",@"Open this window");
    labelIn(prefs,NSMakeRect(21,60,230,20),shortcut,13,NSFontWeightRegular,text);
    labelIn(prefs,NSMakeRect(270,60,119,21),@"⌃ ⌥ ⌘ I",14,NSFontWeightMedium,NSColor.secondaryLabelColor).alignment=NSTextAlignmentRight;
    _keySwitch=switchIn(prefs,59,shortcut,self,@selector(hotkeyChange:));
    divider(prefs,49);
    labelIn(prefs,NSMakeRect(21,16,230,21),L(@"界面语言",@"Language"),13,NSFontWeightRegular,text);
    NSPopUpButton *lang=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(330,12,131,29) pullsDown:NO];
    [lang addItemsWithTitles:@[@"简体中文",@"English"]];[lang selectItemAtIndex:showEnglish?1:0];
    [lang setAccessibilityLabel:L(@"语言",@"Language")];lang.target=self;lang.action=@selector(languageChange:);[prefs addSubview:lang];

    _advancedButton=[NSButton buttonWithTitle:@"" target:self action:@selector(toggleAdvanced:)];
    _advancedButton.frame=NSMakeRect(8,8,460,38);
    _advancedButton.bordered=NO;_advancedButton.alignment=NSTextAlignmentLeft;
    _advancedButton.font=[NSFont systemFontOfSize:13 weight:NSFontWeightMedium];
    _advancedButton.imagePosition=NSImageLeft;
    _advancedButton.imageHugsTitle=YES;
    [basic addSubview:_advancedButton];
    _advancedOptions=[[NSView alloc] initWithFrame:NSMakeRect(0,0,480,147)];
    _advancedOptions.hidden=YES;[v addSubview:_advancedOptions];
    NSView *advanced=surface(_advancedOptions,NSMakeRect(0,8,480,139));
    NSString *position=L(@"同步 iPad 位置",@"Sync iPad position");
    labelIn(advanced,NSMakeRect(21,105,350,20),position,13,NSFontWeightSemibold,text);
    _positionSwitch=switchIn(advanced,104,position,self,@selector(positionChoice:));
    _positionSwitch.toolTip=L(@"仅限一台主屏和一台 iPad。关闭后保留已保存的排列。",@"For one monitor and one iPad. Turning this off keeps the saved arrangement.");
    labelIn(advanced,NSMakeRect(21,83,435,19),L(@"下次开启高刷时，让原生随航沿用上次的 iPad 位置。",@"Use the last high refresh position for native Sidecar on reconnect."),12.5,NSFontWeightRegular,NSColor.secondaryLabelColor);
    divider(advanced,74);
    NSString *protect=L(@"保持主屏设置",@"Keep main display settings");
    labelIn(advanced,NSMakeRect(21,44,350,20),protect,13,NSFontWeightSemibold,text);
    _mainSwitch=switchIn(advanced,43,protect,self,@selector(mainChoice:));
    _mainNote=paragraph(advanced,NSMakeRect(21,1,435,42),@"");
    [self layoutAdvanced];
}
- (NSString *)soloSteps {
    NSString *intro=!_plan.enabled?L(@"先在菜单栏开启「USB 自动连接」。",@"Turn on USB auto-connect in the menu bar first."):
        ![[self soloPreferences] stringForKey:@"PairedSidecarID"].length?
        L(@"先在接有显示器时用 USB 连接一次 iPad。",@"Connect your iPad over USB once with the monitor attached."):
        L(@"Mac 须已登录、解锁并保持唤醒。备好能接回的显示器。",@"Keep the Mac signed in, awake and unlocked. Have a monitor ready.");
    NSString *steps=L(@"1. 开启「iPad 单屏」，键鼠保持连接到 Mac。\n\n2. USB 高刷时只拔主屏视频线。也可以先拔主屏，再用 USB 接入已配对的 iPad。\n\n3. 首次看到可用的桌面后，在 15 秒内点「保留虚拟主屏」。下次使用同一台已配对的 iPad 时自动保留。关闭「iPad 单屏」可清除记录。\n\n没有画面或准备退出应用时，请接回显示器。单屏不支持开机登录。",
                      @"1. Enable iPad only. Keep your keyboard and mouse connected to the Mac.\n\n2. During USB high refresh, unplug only the monitor cable. Or connect the paired iPad by USB after removing the monitor.\n\n3. When prompted, click Keep virtual display within 15 seconds if the desktop works. SideFlash remembers this paired iPad until you turn off iPad only.\n\nReconnect a monitor if the screen is blank or before quitting. Startup login screens are unavailable.");
    return [NSString stringWithFormat:@"%@\n\n%@",intro,steps];
}
- (void)soloHelp:(id)sender {
    NSAlert *sheet=[NSAlert new];
    sheet.messageText=L(@"如何使用 iPad 单屏",@"How to use iPad only");
    sheet.informativeText=[self soloSteps];
    [sheet addButtonWithTitle:L(@"知道了",@"Done")];
    [sheet beginSheetModalForWindow:_panel completionHandler:nil];
}
- (void)soloChange:(NSSwitch *)sender {
    if(_tryingPrimary||soleDisplay()||(!_plan.enabled&&sender.state==NSControlStateValueOn)){
        [self refreshTools];return;
    }
    _allowSolo=sender.state==NSControlStateValueOn;
    NSUserDefaults *prefs=[self soloPreferences];
    if(!_allowSolo)[prefs removeObjectForKey:confirmedSoloKey];
    [prefs setBool:_allowSolo forKey:@"SoloVirtual"];
    [prefs setBool:_allowSolo forKey:@"SoloUSB"];
    [prefs synchronize];
    [self refreshTools];
}
