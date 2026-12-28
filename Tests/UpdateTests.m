#define main originalSwitch
#import "Source/Switch.m"
#undef main
#include <assert.h>
@interface FakeUpdater:NSObject
@property BOOL automaticallyChecksForUpdates,automaticallyDownloadsUpdates;
@end
@implementation FakeUpdater
- (id)updater {return self;}
- (NSString *)displayVersionString {return @"1.16";}
@end
@interface UpdatePolicyTest:PadSwitch
@property BOOL desktop;
@end
@implementation UpdatePolicyTest
- (BOOL)hasUpdateDesktop {return self.desktop;}
- (void)runChecks {
    if(displays(NO)){
        assert(![super hasUpdateDesktop]);
        puts("PASS connected Sidecar display blocks updater restart");
    }
    FakeUpdater *u=[FakeUpdater new];_updates=(id)u;
    _dailySwitch=[NSSwitch new];_installSwitch=[NSSwitch new];
    _dailySwitch.state=NSControlStateValueOn;[self updateChoice:_dailySwitch];
    assert(u.automaticallyChecksForUpdates&&!u.automaticallyDownloadsUpdates);
    _installSwitch.state=NSControlStateValueOn;[self updateChoice:_installSwitch];
    assert(u.automaticallyDownloadsUpdates);
    __block int resumed=0;
    void (^resume)(void)=^{resumed++;};
    assert([self updater:(id)u willInstallUpdateOnQuit:(id)u immediateInstallationBlock:resume]);
    [self tryPendingUpdate];[self tryPendingUpdate];assert(!resumed);
    self.desktop=YES;
    self.phase=Live;assert(![self canRestartForUpdate]);
    self.phase=Starting;assert(![self canRestartForUpdate]);
    self.phase=Stopping;assert(![self canRestartForUpdate]);
    self.phase=Idle;assert([self canRestartForUpdate]);
    _unplug=NSTask.new;assert(![self canRestartForUpdate]);_unplug=nil;
#define BLOCKED(flag) flag=YES;assert(![self canRestartForUpdate]);[self tryPendingUpdate];flag=NO
    BLOCKED(_tryingPrimary);BLOCKED(_soloActive);BLOCKED(_waitingMirror);
    BLOCKED(_plan.asleep);BLOCKED(_locked);BLOCKED(_plan.pending);
    BLOCKED(_plan.wakeWindow);BLOCKED(_handoverCable);BLOCKED(_keptPad);
    [self tryPendingUpdate];assert(!resumed);
    BLOCKED(_locked);
    [self tryPendingUpdate];assert(!resumed);
    [self tryPendingUpdate];[self tryPendingUpdate];assert(resumed==1&&!_updateWait);
    assert(![self updater:(id)u shouldPostponeRelaunchForUpdate:(id)u untilInvokingBlock:resume]);
    self.desktop=NO;
    assert([self updater:(id)u shouldPostponeRelaunchForUpdate:(id)u untilInvokingBlock:resume]);
    [self tryPendingUpdate];assert(resumed==1);
    self.desktop=YES;[self tryPendingUpdate];[self tryPendingUpdate];assert(resumed==2);
    [self updaterWillRelaunchApplication:(id)u];_soloActive=YES;
    assert([self applicationShouldTerminate:NSApp]==NSTerminateCancel&&!self.quitting);
    _soloActive=NO;
    assert([self updater:(id)u willInstallUpdateOnQuit:(id)u immediateInstallationBlock:resume]);
    _dailySwitch.state=NSControlStateValueOff;[self updateChoice:_dailySwitch];
    [self tryPendingUpdate];[self tryPendingUpdate];
    assert(!u.automaticallyChecksForUpdates&&!u.automaticallyDownloadsUpdates&&resumed==2);
    [self clearPendingUpdate];
    puts("PASS automatic and manual updates wait for stable idle desktop, cancel on last-second solo, lock, handoff, sleep and opt-out");
}
@end
int main(void){@autoreleasepool{
    [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyProhibited];
    [NSApp finishLaunching];[[UpdatePolicyTest new] runChecks];
    return 0;
}}
