// Short-lived, user-initiated USB measurement. Process lines in memory,
// returning only numeric frame totals and elapsed time on stdout.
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
static CFStringRef (*deviceValue)(DeviceRef,CFStringRef,CFStringRef);
static int (*openService)(DeviceRef,CFStringRef,CFDictionaryRef,DeviceRef*);
static int (*receiveBytes)(DeviceRef,void*,int),(*invalidate)(DeviceRef);
static uint32_t port;
static uint64_t connection;
static BOOL started;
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
static void onNotice(Notice *n,void *context){
    if(n->event!=1 || started || !n->device || devicePort(n->device)!=port)return;
    DeviceRef d=n->device;
    if(soleUSBPad()!=connection)exit(42);
    started=YES;
    if(connectDevice(d))exit(41);
    if(isPaired(d)!=1 || startSession(d)){disconnectDevice(d);exit(41);}
    NSString *kind=CFBridgingRelease(deviceValue(d,NULL,CFSTR("ProductType")));
    DeviceRef relay=NULL;
    int rc=[kind hasPrefix:@"iPad"]?openService(d,CFSTR("com.apple.syslog_relay"),NULL,&relay):1;
    endSession(d);disconnectDevice(d);
    if(rc || !relay)exit(41);
    rc=measure(relay);
    invalidate(relay);
    exit(rc);
}
int main(void){@autoreleasepool{
    alarm(27);
    connection=usbPadAtPort(&port);
    if(!connection||!port||!wiredSession())return 42;
    if(!loadAPI())return 40;
    DeviceRef sub=NULL;
    if(subscribe(onNotice,0,0,NULL,&sub))return 41;
    CFRunLoopRunInMode(kCFRunLoopDefaultMode,7,false);
    return 41;
}}
