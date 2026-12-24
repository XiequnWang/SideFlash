#pragma once
@protocol SessionDetails <NSObject>
+ (id)sharedManager;
- (NSArray *)connectedDevices;
- (NSArray *)devices;
- (id)configForDevice:(id)dev;
@end
static id<SessionDetails> sessionManager(void){
    static id<SessionDetails> info;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        if(dlopen("/System/Library/PrivateFrameworks/SidecarCore.framework/SidecarCore",RTLD_LAZY)){
            Class cls=NSClassFromString(@"SidecarDisplayManager");
            if([cls respondsToSelector:@selector(sharedManager)])info=[(Class<SessionDetails>)cls sharedManager];
        }
    });
    return info;
}
static id currentConfiguration(void){
    @try{
        id<SessionDetails> info=sessionManager();
        NSArray *a=info.connectedDevices;
        return a.count==1?[info configForDevice:a.firstObject]:nil;
    }@catch(id error){return nil;}
}
static LinkType currentTransport(void){
    @try {
        int t=[[currentConfiguration() valueForKey:@"transport"] intValue];
        if(t==2)return LinkWired;
        if(t==1)return LinkWireless;
    }@catch(id error){}
    return LinkUnknown;
}
static BOOL currentLowLatency(void){
    @try {
        id config=currentConfiguration();
        return [[config valueForKey:@"transport"] intValue]==2&&[[config valueForKey:@"lowLatency"] boolValue];
    }@catch(id error){return NO;}
}
static inline NSString *activePadIdentifier(void){
    @try {
        NSArray *devices=sessionManager().connectedDevices;
        id key=devices.count==1?[devices.firstObject valueForKey:@"identifier"]:nil;
        return [key isKindOfClass:NSUUID.class]?[key UUIDString]:nil;
    }@catch(id error){return nil;}
}
