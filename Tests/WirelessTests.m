#define main originalDriver
#include "Source/Driver.m"
#undef main
#include <assert.h>

@interface WirelessMock : NSObject
@property NSArray *devices,*connectedDevices;
@property NSError *failure;
@property int calls,link,closes;
@end
@implementation WirelessMock
- (id)configForDevice:(id)device {return @{@"transport":@(self.link)};}
- (void)connectToDevice:(id)d withConfig:(id)cfg completion:(void(^)(NSError*))done {
    assert(!cfg&&d==self.devices.lastObject);
    self.calls++;
    if(!self.failure)self.connectedDevices=@[d];
    done(self.failure);
}
- (void)disconnectFromDevice:(id)d completion:(void(^)(NSError*))done{
    assert(d==self.devices.lastObject);
    self.closes++;self.connectedDevices=@[];done(nil);
}
@end
int main(void){@autoreleasepool{
    WirelessMock *fake=[WirelessMock new];mgr=(id<Man>)fake;
    NSUUID *pad=NSUUID.UUID;
    fake.devices=@[@{@"identifier":NSUUID.UUID},@{@"identifier":pad}];
    NSString *key=pad.UUIDString;
    BOOL (^yes)(void)=^BOOL{return YES;};
    ScreenID (^screen)(void)=^ScreenID{return fake.connectedDevices.count?17:0;};
    fake.link=1;
    assert(wifiSessionForTarget(nil,NO,yes,screen)==46);
    assert(wifiSessionForTarget(key,NO,^BOOL{return NO;},screen)==35);
    fake.connectedDevices=@[fake.devices.firstObject];
    assert(wifiSessionForTarget(key,NO,yes,screen)==49);
    assert(wifiSessionForTarget(key,YES,yes,screen)==49);
    fake.connectedDevices=fake.devices;
    assert(wifiSessionForTarget(key,NO,yes,screen)==49);
    fake.connectedDevices=@[];
    assert(!fake.calls&&!fake.closes);
    NSError *busy=[NSError errorWithDomain:@"SidecarErrorDomain" code:-455 userInfo:nil];
    fake.failure=[NSError errorWithDomain:@"Wrapper" code:42 userInfo:@{NSUnderlyingErrorKey:busy}];
    assert(wifiSessionForTarget(key,NO,yes,screen)==45);
    assert(wirelessError([NSError errorWithDomain:@"Other" code:-455 userInfo:nil])==48);
    fake.failure=nil;
    assert(wifiSessionForTarget(key,NO,yes,screen)==0);
    assert(wifiSessionForTarget(key,NO,yes,screen)==0&&fake.calls==2);
    fake.link=2;
    assert(wifiSessionForTarget(key,YES,yes,screen)==49&&!fake.closes);
    fake.link=1;
    assert(!wifiSessionForTarget(key,YES,yes,screen)&&fake.closes==1);
    assert(!wifiSessionForTarget(key,YES,yes,screen)&&fake.closes==1);
    puts("PASS wireless paired selection, busy conflict, cancellation, reuse, USB protection and manual disconnect");
    fake.connectedDevices=fake.devices;
    assert(disconnectRemovedTarget(key,yes,screen)==35);
    fake.connectedDevices=@[fake.devices.firstObject];
    assert(disconnectRemovedTarget(key,yes,screen)==35);
    fake.connectedDevices=@[fake.devices.lastObject];
    __block int checked=0;
    assert(disconnectRemovedTarget(key,^BOOL{return ++checked==1;},screen)==35);
    assert(fake.closes==1);
    for(int link=1;link<=2;link++){
        fake.link=link;
        assert(!disconnectRemovedTarget(key,yes,screen));
        assert(fake.closes==1+link&&!fake.connectedDevices.count);
        fake.link=1;
        assert(!wifiSessionForTarget(key,NO,yes,screen));
        assert(fake.connectedDevices.count==1);
    }
    assert(fake.calls==4&&fake.closes==3);
    puts("PASS unplug closes the same wired or migrated session once, respects cancellation and allows subsequent manual Wi-Fi");
    return 0;
}}
