@protocol Man <NSObject>
+ (id)sharedManager;
- (NSArray*)connectedDevices;
- (NSArray*)devices;
- (id)configForDevice:(id)d;
- (void)disconnectFromDevice:(id)d completion:(void(^)(NSError*))done;
- (void)connectToDevice:(id)d withConfig:(id)cfg completion:(void(^)(NSError*))done;
@end
static id<Man> mgr;
static id property(id obj, NSString *key){
    @try{return [obj valueForKey:key];}@catch(id e){return nil;}
}
static id controlledPad(void){
    NSArray *a=mgr.connectedDevices;
    return a.count==1?a.firstObject:nil;
}
static int transport(id dev){
    return dev?[property([mgr configForDevice:dev],@"transport") intValue]:0;
}
// A streaming preference is supplied only when creating a USB session.
// The virtual display driver never disconnects or renegotiates that session.
static id makeConfig(BOOL low){
    id cfg=[NSClassFromString(@"SidecarDisplayConfig") new];
    if(![cfg respondsToSelector:NSSelectorFromString(@"setTransport:")]||
       ![cfg respondsToSelector:NSSelectorFromString(@"setFramerate:")])return nil;
    [cfg setValue:@2 forKey:@"transport"];
    [cfg setValue:@60 forKey:@"framerate"];
    if(low){
        if(![cfg respondsToSelector:NSSelectorFromString(@"setLowLatency:")])return nil;
        [cfg setValue:@YES forKey:@"lowLatency"];
        if(![property(cfg,@"lowLatency") boolValue])return nil;
    }
    return [property(cfg,@"transport") intValue]==2&&[property(cfg,@"framerate") intValue]==60?cfg:nil;
}
static BOOL disconnectPad(id device) {
    __block BOOL done=NO,ok=NO;
    void (^result)(NSError*)=^(NSError *e){
        dispatch_async(dispatch_get_main_queue(), ^{
            if(e)show("session error %s %ld",e.domain.UTF8String,(long)e.code);
            ok=e==nil; done=YES;
        });
    };
    [mgr disconnectFromDevice:device completion:result];
    for(int i=0;i<180&&!done;i++)spin(0.1);
    if(!done)show("request timeout");
    return ok;
}
