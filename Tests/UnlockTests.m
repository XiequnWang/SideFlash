// Isolate the actual auto-connect and menu paths from USB, Sidecar and user defaults.
#import "Source/Display.h"
#import "Source/USB.h"
#import "Source/MainDisplay.h"
static uint64_t testCable=42;
static ScreenID attachedPad;
#define soleUSBPad() testCable
#define displays(unused) attachedPad
#define soleDisplay() (attachedPad!=0)
#define independentMain(screen) (attachedPad==0)
#define unlockedConsole() YES
#define main originalSwitch
#include "Source/Switch.m"
#undef main
#include <assert.h>

@interface UnlockTest : PadSwitch
@property int requests,checks;
@property double delay;
@end
@implementation UnlockTest
- (void)scheduleAuto:(double)delay { self.delay=delay; }
- (void)checkUnlock:(uint64_t)cable {
    assert(cable==42);self.checks++;
    _unlockProbe=NSTask.new;
}
- (void)drawState { [self updateTrackingConnection]; }
- (void)launch:(Mode)mode { assert(mode==Connect);self.requests++; }
- (void)launch:(Mode)mode continuing:(BOOL)flag { abort(); }
- (void)usbUpdated { [self cancelUnlockCheck];changeCable(&_plan,testCable); }
- (void)read:(int)reading {
    [self attemptAuto];assert(_unlockProbe);
    _unlockProbe=nil;[self advanceAuto:reading];
}
- (void)testLockResume {
    for(int i=0;i<9;i++){
        _plan=(ConnectionPolicy){.cable=42,.enabled=i!=1,.asleep=i==2,.paused=i==3};
        _disconnectOnLock=i!=4;_locked=i==5;
        _lockReturn=42;testCable=i==6?43:42;attachedPad=i==7?1:0;
        [self finishLockDisconnect:i==8?36:0];
        assert(!_lockReturn&&_plan.pending==(i==0)&&[self waitingForPad]==(i==0));
        [self cancelUnlockCheck];
    }
    assert(![self canWatchLock]);
    puts("PASS resume on same cable only, respecting opt-out, sleep, pause, lock, unavailable monitor and failed disconnect");
}
- (void)run {
    LockEdge edge={0};
    assert(!confirmedLock(&edge,PadLocked)&&!confirmedLock(&edge,PadLocked));
    assert(!confirmedLock(&edge,PadUnlocked)&&!confirmedLock(&edge,PadLocked));
    assert(!confirmedLock(&edge,41)&&!confirmedLock(&edge,PadLocked));
    assert(!confirmedLock(&edge,PadUnlocked)&&!confirmedLock(&edge,PadLocked));
    assert(confirmedLock(&edge,PadLocked));
    puts("PASS lock monitor requires unlock then two consecutive locked samples");
    _plan=(ConnectionPolicy){.cable=42,.enabled=true,.pending=true};
    assert([self glyph]==GlyphOff);
    NSMenuItem *first=[self makeMenu].itemArray.firstObject;
    _trackingConnection=first;
    assert(first.enabled);
    [self read:PadLocked];
    assert([self glyph]==GlyphLocked);
    assert([self waitingForPad]&&!first.enabled&&[first.title containsString:@"解锁"]);
    showEnglish=YES;
    NSMenuItem *locked=[self makeMenu].itemArray.firstObject;
    assert(!locked.enabled&&[locked.title isEqual:@"Unlock iPad to connect"]);
    [self connectUSB:first];
    for(int i=0;i<65;i++)[self read:i%2?41:PadLocked];
    assert(self.delay>=5&&_plan.pending&&!self.requests&&[self waitingForPad]);
    [self read:PadUnlocked];[self attemptAuto];
    assert(self.requests==1&&!_plan.pending&&![self waitingForPad]);
    puts("PASS iPad lock waits, bilingual menu, stale click, transient unknown, backoff and one launch on unlock");

    planStart(&_plan);
    [self attemptAuto];NSTask *stale=_unlockProbe;
    int checks=self.checks;[self attemptAuto];assert(checks==self.checks);
    [self locked:nil];[self unlockChecked:stale];[self attemptAuto];
    assert(!_unlockProbe&&self.requests==1);
    _locked=NO;
    [self read:PadLocked];[self attemptAuto];stale=_unlockProbe;
    testCable=0;[self usbUpdated];[self unlockChecked:stale];
    assert(![self waitingForPad]&&!_plan.pending&&self.requests==1);
    testCable=42;[self usbUpdated];
    [self read:PadLocked];[self nap:nil];[self advanceAuto:PadUnlocked];
    assert(!_plan.pending&&![self waitingForPad]&&self.requests==1);
    wakeNow(&_plan,42);[self read:PadLocked];setAutomatic(&_plan,false);
    [self advanceAuto:PadUnlocked];assert(self.requests==1);
    [self cancelUnlockCheck];setAutomatic(&_plan,true);
    [self read:41];assert(self.requests==1&&_plan.pending);
    [self read:42];assert(self.requests==2&&!_plan.pending);
    planStart(&_plan);attachedPad=123;checks=self.checks;
    [self attemptAuto];assert(!_plan.pending&&self.requests==2&&self.checks==checks);
    assert([self glyph]==GlyphNative);
    puts("PASS lock probe cancellation, USB removal, sleep, auto off, unavailable flag and existing sole display");
}
@end
int main(void){@autoreleasepool{
    [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyProhibited];
    [NSApp finishLaunching];
    showEnglish=NO;
    [[UnlockTest new] testLockResume];
    [[UnlockTest new] run];
}}
