#define main originalSwitch
#import "Source/Switch.m"
#undef main
#include <assert.h>

// A real AppKit deferred quit with a simulated worker and monitor. No
// display calls or actual connection changes are needed for this test.
@interface FinishedJob : NSObject
@end
@implementation FinishedJob
- (int)terminationStatus { return 0; }
@end
@interface QuitTrial : PadSwitch
@property NSInteger reads;
@end
@implementation QuitTrial
- (MainDisplayState *)readMainDisplay {
    MainDisplayState *s=MainDisplayState.new;
    s.screen=2;s.uuid=@"test";s.mode=@[@160];s.hdr=@YES;
    s.otherScreens=NSSet.set;s.sidecar=(_reads++==0)?[NSSet setWithObject:@3]:NSSet.set;
    return s;
}
- (BOOL)adjustingDisplays {return NO;}
- (void)drawState {}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    self.worker=(NSTask *)[FinishedJob new];self.current=Standard;self.phase=Live;
    dispatch_async(dispatch_get_main_queue(),^{[NSApp terminate:nil];});
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)app {
    NSApplicationTerminateReply answer=[super applicationShouldTerminate:app];
    assert(answer==NSTerminateLater);
    NSTask *job=self.worker;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{[self workerExited:job];});
    return answer;
}
- (void)applicationWillTerminate:(NSNotification *)n {
    assert(_reads==3&&!_baseline&&!_awaitingQuit&&!_displayWarning);
    puts("PASS deferred quit completes both display checks in the termination run loop");
    fflush(stdout);
}
@end
int main(void){@autoreleasepool{
    alarm(7);
    NSApplication *app=NSApplication.sharedApplication;
    [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
    __attribute__((objc_precise_lifetime)) QuitTrial *trial=[QuitTrial new];app.delegate=trial;
    [app run];return 1;
}}
