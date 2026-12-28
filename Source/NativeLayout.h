#pragma once
// Only the plain two-screen desktop is eligible. Never commit a layout
// containing one of our temporary virtual displays or a different monitor.
static BOOL nativePairUnchanged(CGRect original,NSString *key){
    return !stopped()&&unlockedConsole()&&validPad()&&independentMain(primary)&&
        CGDisplayIsActive(pad)&&!CGDisplayIsInMirrorSet(pad)&&
        CGRectEqualToRect(original,CGDisplayBounds(pad))&&
        [key isEqual:placementKeyFor(original.origin,0)]&&
        ![NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier isEqual:@"com.apple.systempreferences"];
}
static void prepareNativeLayout(CGRect native){
    NSUserDefaults *store=scaleStore();
    NSString *stamp=NSProcessInfo.processInfo.environment[nativeHDRKey];
    BOOL sync=[store boolForKey:@"SyncSidecarPosition"];
    if(!sync&&!stamp.length)return;
    NSString *key=placementKeyFor(native.origin,0);
    if(!key||!nativePairUnchanged(native,key))return;
    if(stamp.length&&![store boolForKey:@"DisableMainProtection"]){
        spin(.20);
        MainDisplayState *now=MainDisplayState.read;
        DisplayFunctions f=displayFunctions();
        if(f.set&&[stamp isEqual:nativeStamp(now,pad)]&&nativePairUnchanged(native,key)&&
           ![store boolForKey:@"DisableMainProtection"]){
            f.set(primary,!now.hdr.boolValue);
            for(int i=0;i<12&&!stopped()&&CGMainDisplayID()==primary;i++){
                spin(.05);
                if(![MainDisplayState.read.hdr isEqual:now.hdr])break;
            }
        }
    }
    CGPoint saved,target;
    if(!sync||!savedPoint(store,key,&saved))return;
    CGRect mirror={saved,CGSizeMake(layout.width,layout.height)};
    if(!projectOrigin(CGDisplayBounds(primary),mirror,native.size,&target)||
       CGPointEqualToPoint(native.origin,target)||!nativePairUnchanged(native,key))return;
    // Opt-in. Ask macOS to remember only the native iPad origin. Keep
    // resolution, scaling, main display and all mirror changes separate.
    CGError result=commitDisplayChange(kCGConfigurePermanently,^CGError(CGDisplayConfigRef c){
        return CGConfigureDisplayOrigin(c,pad,target.x,target.y);
    });
    if(result)return;
    CGRect intended={target,native.size};
    for(int i=0;i<10&&!stopped()&&!CGRectEqualToRect(intended,CGDisplayBounds(pad));i++)spin(.05);
    NSString *updated=placementKeyFor(target,0);
    if(updated&&nativePairUnchanged(intended,updated))saveOrigin(store,updated,saved);
}
