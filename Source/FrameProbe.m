// Separate, short-lived USB operations. Only a user-initiated measurement
// opens the log relay. The lock check reads one boolean and exits silently.
#import <Foundation/Foundation.h>
#import "USB.h"
#include "FrameStats.h"
#include <dlfcn.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
typedef void *DeviceRef;
typedef struct {DeviceRef device; unsigned int event; void *context;} Notice;
static int (*subscribe)(void(*)(Notice*,void*),int,int,void*,DeviceRef*);
static unsigned int (*devicePort)(DeviceRef);
static int (*isPaired)(DeviceRef),(*connectDevice)(DeviceRef),(*startSession)(DeviceRef);
static int (*endSession)(DeviceRef),(*disconnectDevice)(DeviceRef);
static CFTypeRef (*deviceValue)(DeviceRef,CFStringRef,CFStringRef);
static int (*openService)(DeviceRef,CFStringRef,CFDictionaryRef,DeviceRef*);
static int (*receiveBytes)(DeviceRef,void*,int),(*invalidate)(DeviceRef);
static uint32_t port;
static uint64_t connection;
static BOOL started,lockCheck,watchLock;
@protocol SidecarQuery <NSObject>
+ (id)sharedManager;
- (NSArray*)connectedDevices;
- (id)configForDevice:(id)device;
@end
static BOOL wiredSession(void){
    if(!dlopen("/System/Library/PrivateFrameworks/SidecarCore.framework/SidecarCore",RTLD_LAZY))return NO;
    @try {
        id<SidecarQuery> manager=[(Class<SidecarQuery>)NSClassFromString(@"SidecarDisplayManager") sharedManager];
        [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.65]];
        NSArray *pads=manager.connectedDevices;
        if(pads.count!=1)return NO;
        id cfg=[manager configForDevice:pads.firstObject];
        return [[cfg valueForKey:@"transport"] intValue]==2;
    }@catch(id error){return NO;}
}
static BOOL loadAPI(void){
    void *handle=dlopen("/System/Library/PrivateFrameworks/MobileDevice.framework/MobileDevice",RTLD_LAZY|RTLD_LOCAL);
    if(!handle)return NO;
#define LOAD(field,key) if(!(field=dlsym(handle,#key)))return NO
    LOAD(subscribe,AMDeviceNotificationSubscribe);
    LOAD(devicePort,AMDeviceUSBLocationID);
    LOAD(isPaired,AMDeviceIsPaired);
    LOAD(connectDevice,AMDeviceConnect);
    LOAD(startSession,AMDeviceStartSession);
    LOAD(endSession,AMDeviceStopSession);
    LOAD(disconnectDevice,AMDeviceDisconnect);
    LOAD(deviceValue,AMDeviceCopyValue);
    if(lockCheck)return YES;
    LOAD(openService,AMDeviceSecureStartService);
    LOAD(receiveBytes,AMDServiceConnectionReceive);
    LOAD(invalidate,AMDServiceConnectionInvalidate);
#undef LOAD
    return YES;
}
static int measure(DeviceRef service){
    FrameStats stats={0};
    char bytes[4096],line[8192];
    size_t used=0;
    bool overflow=false;
    while(getppid()!=1){
        int n=receiveBytes(service,bytes,sizeof bytes);
        if(n<=0 || n>sizeof bytes)return 42;
        for(int i=0;i<n;i++){
            if(bytes[i] && bytes[i]!='\n'){
                if(used+1<sizeof line)line[used++]=bytes[i];
                else overflow=true;
                continue;
            }
            if(!overflow && used){
                line[used]=0;
                double stamp=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e9;
                if(addCounters(&stats,line,stamp)){
                    if(soleUSBPad()!=connection)return 42;
                    printf("%d %d %.6f\n",stats.enqueued,stats.displayed,stats.seconds);
                    return 0;
                }
            }
            used=0;overflow=false;
        }
    }
    return 42;
}
static int readLock(DeviceRef d){
    CFTypeRef value=deviceValue(d,NULL,CFSTR("PasswordProtected"));
    int result=41;
    if(value&&CFGetTypeID(value)==CFBooleanGetTypeID())
        result=CFBooleanGetValue((CFBooleanRef)value)?PadLocked:PadUnlocked;
    if(value)CFRelease(value);
    return result;
}
static int observeLock(DeviceRef d){
    LockEdge edge={0};
    // Keep one helper for the active session instead of launching one per
    // sample. Bound every call and stop on a change of cable or owner.
    while(getppid()!=1)@autoreleasepool{
        alarm(6);
        if(soleUSBPad()!=connection)return 42;
        int value=readLock(d);
        if(value!=PadLocked&&value!=PadUnlocked)return 41;
        if(confirmedLock(&edge,value))return PadLocked;
        usleep(edge.confirming?850000:1500000);
    }
    return 42;
}
static void onNotice(Notice *n,void *context){
    if(n->event!=1 || started || !n->device || devicePort(n->device)!=port)return;
    DeviceRef d=n->device;
    if(soleUSBPad()!=connection)exit(42);
    started=YES;
    if(connectDevice(d))exit(41);
    if(isPaired(d)!=1 || startSession(d)){disconnectDevice(d);exit(41);}
    if(lockCheck){
        int result=watchLock?observeLock(d):readLock(d);
        endSession(d);disconnectDevice(d);
        exit(soleUSBPad()==connection?result:42);
    }
    NSString *kind=CFBridgingRelease(deviceValue(d,NULL,CFSTR("ProductType")));
    DeviceRef relay=NULL;
    int rc=[kind hasPrefix:@"iPad"]?openService(d,CFSTR("com.apple.syslog_relay"),NULL,&relay):1;
    endSession(d);disconnectDevice(d);
    if(rc || !relay)exit(41);
    rc=measure(relay);
    invalidate(relay);
    exit(rc);
}
int main(int argc,const char **argv){@autoreleasepool{
    watchLock=argc==3&&!strcmp(argv[1],"--watch-lock");
    lockCheck=watchLock||(argc==3&&!strcmp(argv[1],"--lock-state"));
    if(argc!=1&&!lockCheck)return 42;
    alarm(lockCheck?3:27);
    connection=usbPadAtPort(&port);
    if(!connection||!port)return 42;
    if(lockCheck){
        if(connection!=strtoull(argv[2],NULL,10))return 42;
    }else if(!wiredSession())return 42;
    if(!loadAPI())return 40;
    DeviceRef sub=NULL;
    if(subscribe(onNotice,0,0,NULL,&sub))return 41;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,lockCheck?1.5:7,false);
    return 41;
}}
