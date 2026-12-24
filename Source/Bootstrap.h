#pragma once
static BOOL bridgeMode(id<VirtualOutput> bridge,Geometry g,double hz){
    if(!g.scale||g.width*g.scale>4096||g.height*g.scale>4096)return NO;
    id mode=[(id<VirtualMode>)[NSClassFromString(@"CGVirtualDisplayMode") alloc]
             initWithWidth:(unsigned)g.width height:(unsigned)g.height refreshRate:hz];
    id cfg=[NSClassFromString(@"CGVirtualDisplaySettings") new];
    if(!mode||!cfg)return NO;
    [cfg setValue:@(g.scale==2) forKey:@"hiDPI"];[cfg setValue:@[mode] forKey:@"modes"];
    return [bridge applySettings:cfg];
}
// macOS can drop Sidecar when its last independent desktop goes away.
// Keep this one source alive from setup until the user ends the session.
static int startSolo(const char *exe){
    NSUserDefaults *prefs=[[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
    BOOL known=[prefs stringForKey:targetKey].length>0;
    BOOL optIn=primaryEnabled(prefs)&&![prefs boolForKey:@"DisableUSBAutoJoin"];
    uint64_t cable=soleUSBPad();
    if(stopped()||!mayBootstrap(optIn,known,unlockedConsole(),cable!=0,displays(NO)!=0,otherDesktop(0)))return 37;
    id<VirtualSpec> spec=[NSClassFromString(@"CGVirtualDisplayDescriptor") new];
    spec.queue=dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0);
    spec.name=screenLabel(NSLocale.preferredLanguages.firstObject,602);
    spec.maxPixelsWide=4096;spec.maxPixelsHigh=4096;
    spec.sizeInMillimeters=CGSizeMake(300,225);
    spec.vendorID=1439;spec.productID=602;spec.serialNum=0x53634232;
    spec.whitePoint=CGPointMake(.3127,.329);spec.redPrimary=CGPointMake(.64,.33);
    spec.greenPrimary=CGPointMake(.30,.60);spec.bluePrimary=CGPointMake(.15,.06);
    __attribute__((objc_precise_lifetime)) id<VirtualOutput> bridge=
        [(id<VirtualOutput>)[NSClassFromString(@"CGVirtualDisplay") alloc]initWithDescriptor:spec];
    if(!bridge||!bridgeMode(bridge,(Geometry){1920,1080,1},120))return 37;
    spin(1.2);
    if(stopped()||!unlockedConsole()||soleUSBPad()!=cable||!bridge.displayID)return 35;
    NSURL *url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:exe]];
    NSTask *worker=[NSTask new];
    worker.executableURL=url;
    worker.arguments=@[@"attach-known",@(cable).stringValue,@(bridge.displayID).stringValue];
    worker.standardInput=[NSFileHandle fileHandleWithStandardInput];
    NSPipe *report=NSPipe.pipe;worker.standardOutput=report;
    if(![worker launchAndReturnError:NULL])return 16;
    [worker waitUntilExit];
    if(worker.terminationStatus)return worker.terminationStatus;
    spin(1.2);
    if(stopped())return 0;
    NSData *data=[report.fileHandleForReading readDataToEndOfFile];
    NSString *line=[[NSString alloc]initWithData:data encoding:NSASCIIStringEncoding];
    Geometry g={0};ScreenID d=0;
    if(!line.length||sscanf(line.UTF8String,"%u %zu %zu %zu",&d,&g.width,&g.height,&g.scale)!=4||
       !d||!unlockedConsole()||soleUSBPad()!=cable||!bridgeMode(bridge,g,120))return 38;
    spin(1.2);
    if(stopped())return 0;
    NSTask *child=[NSTask new];child.executableURL=url;
    child.arguments=@[@"mirror-primary",@(bridge.displayID).stringValue,@(d).stringValue,@(cable).stringValue,
        @(g.width).stringValue,@(g.height).stringValue,@(g.scale).stringValue];
    child.standardInput=[NSFileHandle fileHandleWithStandardInput];
    child.standardOutput=[NSFileHandle fileHandleWithStandardOutput];
    if(![child launchAndReturnError:NULL])return 38;
    [child waitUntilExit];
    // ARC releases the bridge on every return, including timeout or cancellation.
    return child.terminationStatus;
}
