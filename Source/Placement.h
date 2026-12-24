#pragma once
#include "Arrangement.h"
// The preference is for a virtual mirror only. Never rewrite macOS display
// preferences. A change to the native arrangement or desktop mode wins.
static NSString *placementKey(CGPoint nativeOrigin) {
    ScreenID list[4];
    uint32_t count=0;
    if(CGGetOnlineDisplayList(4,list,&count)!=kCGErrorSuccess||count!=3)return nil;
    for(unsigned i=0;i<count;i++)if(list[i]!=primary&&list[i]!=source&&list[i]!=pad)return nil;
    CFUUIDRef desk=CGDisplayCreateUUIDFromDisplayID(primary);
    CFUUIDRef tablet=CGDisplayCreateUUIDFromDisplayID(pad);
    NSString *key=nil;
    if(desk&&tablet){
        NSString *mainID=CFBridgingRelease(CFUUIDCreateString(NULL,desk));
        NSString *padID=CFBridgingRelease(CFUUIDCreateString(NULL,tablet));
        CGRect monitor=CGDisplayBounds(primary);
        key=[NSString stringWithFormat:@"%@/%@/%.0fx%.0f/%zux%zu/%zu/%.0f,%.0f",
             mainID,padID,monitor.size.width,monitor.size.height,layout.width,layout.height,
             layout.scale,nativeOrigin.x,nativeOrigin.y];
    }
    if(desk)CFRelease(desk);
    if(tablet)CFRelease(tablet);
    return key;
}
static BOOL fitsDesktop(CGPoint point){
    return isfinite(point.x)&&isfinite(point.y)&&sharesDisplayEdge(CGDisplayBounds(primary),
        CGRectMake(point.x,point.y,layout.width,layout.height));
}
static CGPoint rememberedOrigin(NSUserDefaults *store, NSString *key,CGPoint fallback){
    if(!key)return fallback;
    NSDictionary *pref=[store dictionaryForKey:@"MirrorPosition"];
    if(![pref[@"layout"] isEqual:key]||![pref[@"x"] isKindOfClass:NSNumber.class]||
        ![pref[@"y"] isKindOfClass:NSNumber.class])return fallback;
    CGPoint point=CGPointMake([pref[@"x"] doubleValue],[pref[@"y"] doubleValue]);
    return fitsDesktop(point)?point:fallback;
}
static void saveOrigin(NSUserDefaults *store,NSString *key,CGPoint point){
    if(key&&fitsDesktop(point)){
        [store setObject:@{@"layout":key,@"x":@(point.x),@"y":@(point.y)} forKey:@"MirrorPosition"];
        [store synchronize];
    }
}
