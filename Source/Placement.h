#pragma once
#include "Arrangement.h"
// Match the same two displays both before and after adding our virtual
// source. An independent edit of the native layout invalidates an old key.
static NSString *placementKeyFor(CGPoint nativeOrigin,ScreenID virtualID) {
    ScreenID list[4];
    uint32_t count=0;
    if(!pad||!primary||pad==primary||CGGetOnlineDisplayList(4,list,&count)!=kCGErrorSuccess||
       count!=(virtualID?3:2))return nil;
    for(unsigned i=0;i<count;i++)if(list[i]!=primary&&list[i]!=virtualID&&list[i]!=pad)return nil;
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
static NSString *placementKey(CGPoint nativeOrigin){
    return source?placementKeyFor(nativeOrigin,source):nil;
}
static BOOL fitsDesktop(CGPoint point){
    return isfinite(point.x)&&isfinite(point.y)&&sharesDisplayEdge(CGDisplayBounds(primary),
        CGRectMake(point.x,point.y,layout.width,layout.height));
}
static BOOL savedPoint(NSUserDefaults *store, NSString *key,CGPoint *out){
    if(!key)return NO;
    NSDictionary *pref=[store dictionaryForKey:@"MirrorPosition"];
    if(![pref[@"layout"] isEqual:key]||![pref[@"x"] isKindOfClass:NSNumber.class]||
        ![pref[@"y"] isKindOfClass:NSNumber.class])return NO;
    CGPoint point=CGPointMake([pref[@"x"] doubleValue],[pref[@"y"] doubleValue]);
    if(!fitsDesktop(point))return NO;
    *out=point;return YES;
}
static CGPoint rememberedOrigin(NSUserDefaults *store,NSString *key,CGPoint fallback){
    CGPoint point;
    return savedPoint(store,key,&point)?point:fallback;
}
static void saveOrigin(NSUserDefaults *store,NSString *key,CGPoint point){
    if(key&&fitsDesktop(point)){
        [store setObject:@{@"layout":key,@"x":@(point.x),@"y":@(point.y)} forKey:@"MirrorPosition"];
        [store synchronize];
    }
}
