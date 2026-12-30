#define main originalDriver
#include "Source/Driver.m"
#undef main
#include <assert.h>
int main(void){@autoreleasepool{
    NSError *missing=[NSError errorWithDomain:@"SidecarErrorDomain" code:-200 userInfo:nil];
    NSDictionary *nested=@{NSUnderlyingErrorKey:missing};
    assert(usbConnectionFailure(missing)==USBTargetNotReady);
    assert(usbConnectionFailure([NSError errorWithDomain:@"Wrapper" code:1 userInfo:nested])==USBTargetNotReady);
    assert(usbConnectionFailure([NSError errorWithDomain:@"Other" code:-200 userInfo:nil])==34);
    assert(usbConnectionFailure([NSError errorWithDomain:@"SidecarErrorDomain" code:-455 userInfo:nested])==34);
    assert(usbConnectionFailure([NSError errorWithDomain:@"SidecarErrorDomain" code:-201 userInfo:nil])==34);
    assert(usbConnectionFailure(nil)==34);
    puts("PASS USB -200 mapping, wrapped error, domain mismatch, mirroring conflict and timeout");
    NSUserDefaults *prefs=[[NSUserDefaults alloc] initWithSuiteName:@"test.sideflash.solo"];
    assert(positionSyncEnabled(prefs)&&![prefs boolForKey:@"DisableMainProtection"]);
    assert(![prefs objectForKey:@"SyncSidecarPosition"]);
    for(int bits=0;bits<4;bits++){
        [prefs setVolatileDomain:@{@"SyncSidecarPosition":@((bits&1)!=0),@"DisableMainProtection":@((bits&2)!=0)} forName:NSArgumentDomain];
        assert(positionSyncEnabled(prefs)==((bits&1)!=0));
        assert([prefs boolForKey:@"DisableMainProtection"]==((bits&2)!=0));
    }
    puts("PASS advanced defaults on, all explicit preferences preserved, no default written to disk");
    for(int bits=0;bits<4;bits++){
        [prefs setVolatileDomain:@{@"SoloUSB":@((bits&1)!=0),@"SoloVirtual":@((bits&2)!=0)} forName:NSArgumentDomain];
        assert(primaryEnabled(prefs)==(bits==3));
    }
    puts("PASS existing virtual opt-in preserved, retired native and disabled modes stay off");
    Geometry base=geometry(1314,985,2628,1970);
    NSArray *available=@[@"1366x1024",@"1210x834"];
    assert(scaleSelection(base,available,@"1366x1024").width==1366);
    assert(sameGeometry(scaleSelection(base,available,nil),base));
    assert(sameGeometry(scaleSelection(base,available,@"1210x834"),base));
    assert(sameGeometry(scaleSelection(base,available,@"1440x1080"),base));
    puts("PASS compatible HiDPI choice and fallback when display or aspect changes");
    if(!dlopen("/System/Library/PrivateFrameworks/SidecarCore.framework/SidecarCore",RTLD_LAZY)){
        puts("SKIP Sidecar framework unavailable");return 0;
    }
    id cfg=makeConfig();
    assert([property(cfg,@"transport") intValue]==2);
    assert([property(cfg,@"framerate") intValue]==60);
    assert(![property(cfg,@"lowLatency") boolValue]);
    puts("PASS standard wired configuration without a latency override");
    return 0;
}}
