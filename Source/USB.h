#pragma once
#import <IOKit/IOKitLib.h>

// Exit codes from FrameProbe --lock-state. Any other result is inconclusive.
enum { PadUnlocked=0, PadLocked=50 };
// Arm only after a known unlocked sample on this attachment. A transient
// lock or an unavailable reading must never take down a working desktop.
typedef struct { BOOL armed,confirming; } LockEdge;
static inline BOOL confirmedLock(LockEdge *edge,int value){
    if(value==PadUnlocked)edge->armed=YES;
    BOOL locked=edge->armed&&value==PadLocked;
    BOOL confirmed=locked&&edge->confirming;
    edge->confirming=locked;
    return confirmed;
}

// The registry entry ID represents an attachment, not the iPad's serial number.
static inline uint64_t usbPadScan(uint32_t *location,unsigned *found) {
    if(found)*found=UINT_MAX;
    if(location)*location=0;
    io_iterator_t it=IO_OBJECT_NULL;
    if(IOServiceGetMatchingServices(kIOMainPortDefault,IOServiceMatching("IOUSBHostDevice"),&it)!=KERN_SUCCESS) return 0;
    unsigned count=0;
    uint64_t entry=0;
    io_object_t obj;
    while((obj=IOIteratorNext(it))){
        NSString *name=CFBridgingRelease(IORegistryEntryCreateCFProperty(obj,CFSTR("USB Product Name"),NULL,0));
        if([name isEqualToString:@"iPad"]){
            count++;
            if(location){
                NSNumber *port=CFBridgingRelease(IORegistryEntryCreateCFProperty(obj,CFSTR("locationID"),NULL,0));
                *location=port.unsignedIntValue;
            }
            IORegistryEntryGetRegistryEntryID(obj,&entry);
        }
        IOObjectRelease(obj);
    }
    IOObjectRelease(it);
    if(found)*found=count;
    return count==1?entry:0;
}
static inline uint64_t usbPadAtPort(uint32_t *location){return usbPadScan(location,NULL);}
// Multiple iPads or a failed scan must not be mistaken for an unplugged cable.
static inline BOOL noUSBPad(void){
    unsigned count=0;usbPadScan(NULL,&count);return count==0;
}
static inline uint64_t soleUSBPad(void){return usbPadAtPort(NULL);}
