#define main originalDriver
#include "Source/Driver.m"
#undef main
#include <assert.h>
int main(void){@autoreleasepool{
    NSUserDefaults *prefs=[[NSUserDefaults alloc] initWithSuiteName:@"test.sideflash.solo"];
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
    for(int low=0;low<2;low++){
        id cfg=makeConfig(low);
        if(low&&!cfg){puts("SKIP low latency unavailable");continue;}
        assert([property(cfg,@"transport") intValue]==2);
        assert([property(cfg,@"framerate") intValue]==60);
        if(low)assert([property(cfg,@"lowLatency") boolValue]);
    }
    puts("PASS single wired configuration with optional low latency, no connection changes");
    return 0;
}}
