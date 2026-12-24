#pragma once
#import "USB.h"
#import "ConnectionPolicy.h"

@interface USBPadWatcher : NSObject
@property(nonatomic,copy) void (^onUpdate)(void);
@property(nonatomic) IONotificationPortRef port;
@property(nonatomic) io_iterator_t arrival;
@property(nonatomic) io_iterator_t removal;
@end
static void consumeUSBChanges(void *ctx,io_iterator_t it) {
    io_object_t o;
    while((o=IOIteratorNext(it)))IOObjectRelease(o);
    USBPadWatcher *watcher=(__bridge USBPadWatcher *)ctx;
    if(watcher.onUpdate)watcher.onUpdate();
}
@implementation USBPadWatcher
- (BOOL)watch:(void(^)(void))handler {
    _port=IONotificationPortCreate(kIOMainPortDefault);
    if(!_port)return NO;
    IONotificationPortSetDispatchQueue(_port,dispatch_get_main_queue());
    if(IOServiceAddMatchingNotification(_port,kIOFirstMatchNotification,IOServiceMatching("IOUSBHostDevice"),consumeUSBChanges,(__bridge void*)self,&_arrival)!=KERN_SUCCESS)return NO;
    consumeUSBChanges(NULL,_arrival);
    if(IOServiceAddMatchingNotification(_port,kIOTerminatedNotification,IOServiceMatching("IOUSBHostDevice"),consumeUSBChanges,(__bridge void*)self,&_removal)!=KERN_SUCCESS)return NO;
    consumeUSBChanges(NULL,_removal);
    _onUpdate=[handler copy];
    return YES;
}
- (void)dealloc {
    if(_arrival)IOObjectRelease(_arrival);
    if(_removal)IOObjectRelease(_removal);
    if(_port)IONotificationPortDestroy(_port);
}
@end
