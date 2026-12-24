#pragma once
// This path never makes a real monitor secondary, rewrites a global layout,
// or reconnects Sidecar. WindowServer must already have put our display first.
static atomic_bool topologyLost;
static void soloChanged(ScreenID d,CGDisplayChangeSummaryFlags flags,void *context){
    if(((flags&kCGDisplayRemoveFlag)&&(d==source||d==pad)) ||
       ((flags&kCGDisplayAddFlag)&&d!=source&&d!=pad))atomic_store(&topologyLost,true);
}
static BOOL soloPair(BOOL mirrored){
    BOOL ours=source&&pad&&source!=pad&&CGDisplayIsOnline(source)&&
        CGDisplayVendorNumber(source)==1439&&CGDisplayModelNumber(source)==602;
    BOOL extra=NO;
    ScreenID ids[32];uint32_t count=0;
    if(!ours||atomic_load(&topologyLost)||CGGetOnlineDisplayList(32,ids,&count)!=kCGErrorSuccess)return NO;
    for(unsigned i=0;i<count;i++){
        ScreenID d=ids[i];
        if(d!=pad&&d!=source && (CGDisplayIsBuiltin(d)||!placeholderDisplay(CGDisplayVendorNumber(d),CGDisplayModelNumber(d))))extra=YES;
    }
    BOOL match=CGDisplayMirrorsDisplay(pad)==source;
    if(!mirrored && !CGDisplayIsInMirrorSet(pad)&&!CGDisplayIsInMirrorSet(source))match=YES;
    return soloMirrorTarget(ours,CGMainDisplayID()==source,extra,displays(NO)==pad,match,modeIsGood(source));
}
static int mirrorPrimary(uint64_t cable){
    NSUserDefaults *pref=[[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
    if(!cable||cable!=soleUSBPad()||!primaryEnabled(pref)||
       [pref boolForKey:@"DisableUSBAutoJoin"]||!unlockedConsole()||stopped()||!soloPair(NO))return 38;
    if(CGDisplayRegisterReconfigurationCallback(soloChanged,NULL)!=kCGErrorSuccess)return 38;
    @try{
        if(CGDisplayMirrorsDisplay(pad)!=source &&
           apply(^CGError(CGDisplayConfigRef c){return CGConfigureDisplayMirrorOfDisplay(c,pad,source);}))return 38;
        spin(.7);
        if(!soloPair(YES)||stopped()||!unlockedConsole()||soleUSBPad()!=cable)return 38;
        BOOL approved=NO;
        double start=NSProcessInfo.processInfo.systemUptime;
        puts("READY");fflush(stdout);
        while(!exitRequested && getppid()!=1)@autoreleasepool{
            double elapsed=NSProcessInfo.processInfo.systemUptime-start;
            SoloDecision action=soloDecision(soleUSBPad()==cable,soloPair(YES),!exitRequested,approved,elapsed);
            if(action==SoloRelease)return !displays(NO)||soleUSBPad()!=cable?15:38;
            struct pollfd f={STDIN_FILENO,POLLIN,0};
            int n=poll(&f,1,400);
            if(n<0 && errno!=EINTR)return 38;
            if(n>0){
                char answer=0;
                if(!(f.revents&POLLIN)||read(STDIN_FILENO,&answer,1)!=1)return 0;
                if(answer!='K'||approved||NSProcessInfo.processInfo.systemUptime-start>=20)return 38;
                approved=YES;
            }
            spin(.025);
        }
        return 0;
    }@finally{
        CGDisplayRemoveReconfigurationCallback(soloChanged,NULL);
        if(CGDisplayIsOnline(pad)&&CGDisplayMirrorsDisplay(pad)==source&&CGDisplayVendorNumber(source)==1439&&CGDisplayModelNumber(source)==602){
            apply(^CGError(CGDisplayConfigRef c){return CGConfigureDisplayMirrorOfDisplay(c,pad,kCGNullDirectDisplay);});
            spin(.4);
        }
    }
}
