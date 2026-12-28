// Included in PadSwitch. Resolve names only as the user opens the menu.
- (NSString *)preferredWirelessID {
    return preferredWiFi(NSUserDefaults.standardUserDefaults);
}
- (NSDictionary<NSString *,NSString *> *)wirelessChoices {
    @try{return namedPads([sessionManager() devices]);}
    @catch(id error){return @{};}
}
- (BOOL)wirelessReady {
    return unlockedConsole()&&noUSBPad()&&!displays(NO)&&!soleDisplay();
}
- (void)connectWireless:(NSMenuItem *)sender {
    // A menu left open across a plug-in or a connection must do nothing.
    if(_phase!=Idle||_quitting||_locked||_plan.asleep||_worker||_unplug||![self wirelessReady])return;
    NSString *key=canonicalID(sender.representedObject);
    if(!key){[self failure:46];[self drawState];return;}
    _wiredPad=nil;_wiredCable=0;
    userConnect(&_plan);_plan.cable=0;
    _requestedWiFi=key;
    [self launch:ConnectWiFi];
    _requestedWiFi=nil;
}
- (void)configureWireless:(NSMenuItem *)power inMenu:(NSMenu *)menu {
    NSDictionary<NSString *,NSString *> *devices=[self wirelessChoices];
    NSString *preferred=[self preferredWirelessID];
    NSString *name=preferred?devices[preferred]:nil;
    BOOL direct=preferred&&(name||!devices.count);
    power.image=[NSImage imageWithSystemSymbolName:@"wifi" accessibilityDescription:@"Wi-Fi"]?:power.image;
    power.title=L(@"连接 iPad · Wi-Fi",@"Connect iPad · Wi-Fi");
    power.action=@selector(connectWireless:);
    if(direct){
        power.representedObject=preferred;
        power.toolTip=name?[NSString stringWithFormat:L(@"连接 %@ 并开启高刷",@"Connect to %@ and turn on high refresh"),name]:
            L(@"查找上次使用的 iPad 并开启高刷",@"Find the last iPad and turn on high refresh");
        [power setAccessibilityLabel:power.toolTip];
        if(devices.count<2)return;
    }else if(!devices.count){
        power.enabled=NO;
        power.toolTip=L(@"解锁附近的 iPad 后重新打开菜单。",@"Unlock a nearby iPad and reopen the menu.");
        return;
    }
    NSMenuItem *choose=direct?[menu addItemWithTitle:L(@"其他 iPad",@"Other iPads") action:nil keyEquivalent:@""]:power;
    if(!direct)choose.title=L(@"选择 iPad · Wi-Fi",@"Choose iPad · Wi-Fi");
    choose.toolTip=L(@"选择要连接的 iPad，下次可直接连接。",@"Choose an iPad to remember for Wi-Fi.");
    choose.action=NULL;
    NSMenu *list=[[NSMenu alloc]initWithTitle:choose.title];list.autoenablesItems=NO;
    choose.submenu=list;
    for(NSString *key in [devices keysSortedByValueUsingSelector:@selector(localizedStandardCompare:)]){
        if(direct&&[key isEqual:preferred])continue;
        NSString *label=devices[key];
        NSMenuItem *pad=[list addItemWithTitle:label action:@selector(connectWireless:) keyEquivalent:@""];
        pad.image=[NSImage imageWithSystemSymbolName:@"ipad.landscape" accessibilityDescription:nil];
        pad.target=self;pad.representedObject=key;
        pad.enabled=[devices allKeysForObject:label].count==1;
        pad.toolTip=pad.enabled?L(@"连接并开启高刷",@"Connect and turn on high refresh"):
            L(@"多台设备同名，请先在 iPad 上更改名称。",@"Rename one of the iPads to tell them apart.");
    }
}
