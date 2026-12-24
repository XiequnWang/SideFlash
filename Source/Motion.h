#pragma once
// Non-activating, click-through motion target on the iPad only.
static inline ScreenID motionDisplay(void) {
    ScreenID pad=displays(NO);
    if(!pad||CGDisplayIsMain(pad))return 0;
    ScreenID d=CGDisplayMirrorsDisplay(pad)?:pad;
    if(!d)return 0;
    if(CGDisplayIsMain(d)){
        // The only main display eligible for a moving target is the confirmed
        // virtual source of this iPad. Never animate a physical Mac display.
        return d!=pad && CGDisplayVendorNumber(d)==1439 && (CGDisplayModelNumber(d)==602||standardSource(d)) &&
            CGDisplayIsInMirrorSet(d)&&CGDisplayIsOnline(pad)&&CGDisplayIsActive(d)?d:0;
    }
    if(d!=pad&&(CGDisplayVendorNumber(d)!=1439||CGDisplayModelNumber(d)!=120))return 0;
    return d;
}
static inline NSPanel *startMotion(ScreenID display) {
    if(!display||display!=motionDisplay())return nil;
    NSScreen *s=nil;
    for(NSScreen *candidate in NSScreen.screens){
        if([candidate.deviceDescription[@"NSScreenNumber"] unsignedIntValue]==display){s=candidate;break;}
    }
    if(!s)return nil;
    NSRect f=s.visibleFrame;
    NSRect loc=NSMakeRect(NSMaxX(f)-170,NSMinY(f)+12,156,f.size.height-24);
    NSPanel *p=[[NSPanel alloc] initWithContentRect:loc styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
    p.ignoresMouseEvents=YES; p.hidesOnDeactivate=NO;p.hasShadow=NO;
    p.level=NSFloatingWindowLevel; p.releasedWhenClosed=NO;
    p.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorTransient|NSWindowCollectionBehaviorIgnoresCycle;
    p.opaque=NO;p.backgroundColor=NSColor.clearColor;
    CALayer *bg=CALayer.layer;bg.frame=p.contentView.bounds;bg.cornerRadius=16;bg.masksToBounds=YES;
    bg.backgroundColor=[NSColor colorWithSRGBRed:.058 green:.112 blue:.191 alpha:.98].CGColor;
    CALayer *tracks=CALayer.layer;tracks.frame=CGRectMake(0,0,loc.size.width,loc.size.height+192);
    for(int i=0;i<loc.size.height/24+10;i++){
        CALayer *tick=CALayer.layer;
        int mod=i%8;
        CGFloat w=mod==0?116:mod==4?82:42;
        tick.frame=CGRectMake((156-w)*.5,i*24,w,mod==0?8:4);
        tick.backgroundColor=(mod==0?NSColor.systemTealColor:[NSColor colorWithWhite:.68 alpha:.9]).CGColor;
        tick.cornerRadius=2; [tracks addSublayer:tick];
    }
    [bg addSublayer:tracks]; p.contentView.layer=bg;p.contentView.wantsLayer=YES;
    [p setFrame:loc display:YES];[p orderFrontRegardless];
    CABasicAnimation *a=[CABasicAnimation animationWithKeyPath:@"transform.translation.y"];
    a.fromValue=@0;a.toValue=@(-192);a.duration=.4;a.repeatCount=HUGE_VALF;
    a.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionLinear];
    float fps=MAX(1,MIN(120,s.maximumFramesPerSecond));
    a.preferredFrameRateRange=CAFrameRateRangeMake(fps,fps,fps);
    [tracks addAnimation:a forKey:@"moving"];[CATransaction flush];
    return p;
}
