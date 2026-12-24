// Optional foreground integration check. Only our Settings item is enabled.
// Uses the real AppKit menu tracking loop without synthetic system input.
#define main originalSwitch
#import "Source/Switch.m"
#undef main
#include <assert.h>
@interface WindowProbe : PadSwitch <NSMenuDelegate>
@property NSInteger step,actions,presentations;
@property (strong) NSWindow *first;
@property (strong) NSNumber *screenID;
@end
@implementation WindowProbe
- (void)setupAuto { _plan.enabled=NO;_plan.cable=1;[self drawState]; }
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    [super applicationDidFinishLaunching:n];
    showEnglish=YES;
    [self performSelector:@selector(openMenu) withObject:nil afterDelay:.25];
}
- (NSMenu *)makeMenu {
    NSMenu *m=[super makeMenu];m.delegate=self;
    for(NSMenuItem *item in m.itemArray)if(item.action!=@selector(showTools:))item.enabled=NO;
    return m;
}
- (void)selectSettings:(NSMenu *)menu {
    NSInteger i=[menu indexOfItemWithTitle:@"Settings…"];
    assert(i>=0&&[menu itemAtIndex:i].enabled);
    _actions++;
    // Match the pointer at selection time. It may have crossed to the
    // other display while the menu was tracking.
    _screenID=[self invokingScreen].deviceDescription[@"NSScreenNumber"];
    [menu performActionForItemAtIndex:i];
    [menu cancelTrackingWithoutAnimation];
}
- (void)menuWillOpen:(NSMenu *)menu {
    [self performSelector:@selector(selectSettings:) withObject:menu afterDelay:.08 inModes:@[NSEventTrackingRunLoopMode]];
}
- (void)presentTools { _presentations++;[super presentTools]; }
- (void)openMenu {
    [self menu];
    if(_step!=2)[self performSelector:@selector(inspect) withObject:nil afterDelay:.5];
}
// Dock animations can last longer than half a second. Check the restored
// panel on the next turn after AppKit's completion event. alarm() still
// fails the test if the event never arrives.
- (void)windowDidDeminiaturize:(NSNotification *)note {
    if(note.object==_panel&&_step==2)
        [self performSelector:@selector(inspect) withObject:nil afterDelay:0];
}
- (void)inspect {
    if(!_first)_first=_panel;
    assert(_actions==_step+1&&_presentations==_actions&&_panel==_first);
    assert(_panel.visible&&!_panel.miniaturized&&_panel.onActiveSpace);
    assert((_panel.occlusionState&NSWindowOcclusionStateVisible)&&_panel.keyWindow);
    assert([_panel.screen.deviceDescription[@"NSScreenNumber"] isEqual:_screenID]);
    assert(_panel.level==NSNormalWindowLevel&&!self.worker&&!_probe);
    if(_step==0){
        _tabs.selectedSegment=1;[self selectPage:_tabs];
        assert(!_pages[1].hidden&&_page==1);
        [_panel close];
    }else if(_step==1){
        assert(_page==1);[_panel miniaturize:nil];
    }else if(_step==2){
        for(NSScreen *other in NSScreen.screens){
            if([other.deviceDescription[@"NSScreenNumber"] isEqual:_screenID])continue;
            [_panel setFrameOrigin:settingsFrame(_panel.frame,other.visibleFrame,YES).origin];
            break;
        }
        [_panel close];
    }else if(_step==3){
        [self soloHelp:nil];
        [self performSelector:@selector(checkSheet) withObject:nil afterDelay:.4];
        return;
    }else{
        [self showTools:nil];[_panel close];
        [self performSelector:@selector(finishTest) withObject:nil afterDelay:.15];
        return;
    }
    _step++;
    [self performSelector:@selector(openMenu) withObject:nil afterDelay:_step==2?.7:.15];
}
- (void)checkSheet {
    assert(_panel.attachedSheet&&_panel.attachedSheet.visible);
    [_panel endSheet:_panel.attachedSheet];
    _step++;
    [self performSelector:@selector(openMenu) withObject:nil afterDelay:.45];
}
- (void)finishTest {
    assert(!_panel.visible&&_presentations==5);
    puts("PASS 5 menu actions, focus, visibility, reopen, restore, screen selection, Settings tab, help sheet and close cancellation");
    exit(0);
}
@end
int main(void){@autoreleasepool{
    alarm(20);
    NSApplication *app=NSApplication.sharedApplication;
    [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
    __attribute__((objc_precise_lifetime)) WindowProbe *delegate=[WindowProbe new];app.delegate=delegate;
    [app run];return 0;
}}
