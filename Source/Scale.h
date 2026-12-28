#pragma once
// The physical Sidecar target advertises its scaled modes even while mirrored.
// Store one choice per distinct list. Do not reuse a custom resolution on an
// iPad with a different set of supported modes.
static inline NSArray<NSString *> *scaleChoices(ScreenID device){
    if(!device)return @[];
    NSDictionary *options=@{(__bridge NSString *)kCGDisplayShowDuplicateLowResolutionModes:@YES};
    NSArray *modes=CFBridgingRelease(CGDisplayCopyAllDisplayModes(device,(__bridge CFDictionaryRef)options));
    NSMutableSet *choices=[NSMutableSet set];
    for(id value in modes){
        CGDisplayModeRef m=(__bridge CGDisplayModeRef)value;
        Geometry g=geometry(CGDisplayModeGetWidth(m),CGDisplayModeGetHeight(m),
                            CGDisplayModeGetPixelWidth(m),CGDisplayModeGetPixelHeight(m));
        if(g.scale!=2 || (CGDisplayModeGetIOFlags(m)&3)!=3)continue;
        [choices addObject:[NSString stringWithFormat:@"%zux%zu",g.width,g.height]];
    }
    return [choices.allObjects sortedArrayUsingComparator:^NSComparisonResult(NSString *a,NSString *b){
        return [a compare:b options:NSNumericSearch];
    }];
}
static inline NSString *scaleStoreKey(NSArray *choices){
    return [@"Scale_" stringByAppendingString:[choices componentsJoinedByString:@"_"]];
}
static inline NSUserDefaults *scaleStore(void){
    return [[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
}
// The menu and the display helper read preferences in different processes.
// Use the same fallback in both without overwriting an explicit opt-out.
static inline BOOL positionSyncEnabled(NSUserDefaults *store){
    return ![store objectForKey:@"SyncSidecarPosition"]||[store boolForKey:@"SyncSidecarPosition"];
}
static inline Geometry scaleSelection(Geometry base,NSArray *choices,NSString *choice){
    if(!base.scale || !choice || ![choices containsObject:choice])return base;
    size_t w=0,h=0;
    if(sscanf(choice.UTF8String,"%4zux%4zu",&w,&h)!=2 || !w || !h)return base;
    Geometry g=geometry(w,h,2*w,2*h);
    double ratio=((double)w/h)/((double)base.width/base.height);
    return g.scale==2 && fabs(ratio-1)<.015 ? g:base;
}
static inline Geometry preferredGeometry(ScreenID d){
    NSArray *choices=scaleChoices(d);
    return scaleSelection(readGeometry(d),choices,[scaleStore() stringForKey:scaleStoreKey(choices)]);
}
