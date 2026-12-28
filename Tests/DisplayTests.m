#define main originalSwitch
#include "Source/Switch.m"
#undef main
#include <assert.h>

// Every read and write stays in memory, including failed recovery attempts.
@interface FakeDisplay : MainDisplayState
@property(strong) NSMutableArray *writes;
@property BOOL denied;
@end
@implementation FakeDisplay
- (BOOL)restore:(DisplayFix)fix {
    [_writes addObject:@(fix)];
    return !_denied;
}
@end
static FakeDisplay *sample(BOOL attached){
    FakeDisplay *s=[FakeDisplay new];
    s.writes=[NSMutableArray array];s.screen=81;s.uuid=@"main";
    s.mode=@[@1920,@1080,@3840,@2160,@160];s.hdr=@YES;
    s.otherScreens=NSSet.set;s.sidecar=attached?[NSSet setWithObject:@1]:NSSet.set;
    s.factory=[NSURL fileURLWithPath:@"/factory.icc"];s.profileID=@"A";
    return s;
}
@interface SimulatedSwitch:PadSwitch
@property(strong) FakeDisplay *reading;
@property BOOL editing,useTimer;
@end
@implementation SimulatedSwitch
- (MainDisplayState *)readMainDisplay {return self.reading;}
- (BOOL)adjustingDisplays {return self.editing;}
- (void)checkAfter:(double)delay {
    if(self.useTimer)[super checkAfter:delay]; // otherwise advance each sample manually
}
- (void)pair:(FakeDisplay *)now {
    self.reading=now;[self verifyDisplay];[self verifyDisplay];
}
- (FakeDisplay *)begin {
    self.reading=sample(NO);[self protectChange:NO];[self settleDisplay];
    return self.reading;
}
- (void)test {
    FakeDisplay *desk=sample(NO),*native=sample(YES);
    native.sidecar=[NSSet setWithObject:@[@42,@0]];
    assert(!nativeCorrection(desk,native,42));
    native.hdr=@NO;
    NSString *plan=nativeCorrection(desk,native,42);
    assert(plan&&[plan isEqual:nativeStamp(native,42)]);
    assert(!nativeCorrection(desk,native,41));
    assert(!nativeCorrection(sample(YES),native,42));
    native.hdr=@YES;assert(![plan isEqual:nativeStamp(native,42)]);
    desk.hdr=@NO;assert(nativeCorrection(desk,native,42));
    native.mode=@[@1920,@1080,@3840,@2160,@60];assert(!nativeCorrection(desk,native,42));
    native.mode=desk.mode;native.sidecar=[NSSet setWithObject:@[@42,@123]];
    assert(!nativeCorrection(desk,native,42));
    native.sidecar=[NSSet setWithObject:@[@42,@0]];native.otherScreens=desk.otherScreens=[NSSet setWithObject:@21];
    assert(!nativeCorrection(desk,native,42));
    puts("PASS native HDR correction requires an exact, unmirrored, stable two-display transition");
    FakeDisplay *first=[self begin],*changed=sample(YES);
    [self pair:changed];
    assert(!first.writes.count&&!_baseline&&!_displayWarning);
    first=[self begin];changed.hdr=@NO;
    self.reading=changed;[self protectChange:YES];assert(_baseline==first);
    [self pair:changed];assert([first.writes isEqual:@[@(FixHDR)]]);
    [self pair:sample(YES)];assert(!_baseline&&!_displayWarning);
    first=[self begin];first.hdr=@NO;
    [self pair:sample(YES)];assert([first.writes isEqual:@[@(FixHDR)]]);
    [self pair:sample(YES)];assert(first.writes.count==1&&!_displayWarning&&!_baseline&&_reviewBefore);
    [self verifyDisplay];assert(_displayWarning==FieldHDR&&first.writes.count==1);
    self.reading=changed;[self verifyDisplay];assert(!_displayWarning&&!_reviewBefore);
    first=[self begin];first.denied=YES;[self pair:changed];assert(!_displayWarning&&!_baseline&&_reviewBefore);
    [self verifyDisplay];assert(_displayWarning==FieldHDR&&first.writes.count==1);
    first=[self begin];
    changed.mode=@[@1920,@1080,@1920,@1080,@60];
    changed.custom=[NSURL fileURLWithPath:@"/custom.icc"];[self pair:changed];
    changed=sample(YES);changed.hdr=@NO;changed.custom=[NSURL fileURLWithPath:@"/custom.icc"];
    [self pair:changed];changed=sample(YES);changed.custom=[NSURL fileURLWithPath:@"/custom.icc"];
    [self pair:changed];[self pair:sample(YES)];
    NSArray *expected=@[@(FixMode),@(FixHDR),@(FixProfile)];
    assert([first.writes isEqual:expected]&&!_displayWarning&&!_baseline);
    first=[self begin];changed.profileID=@"B";changed.hdr=nil;
    [self pair:changed];assert(!first.writes.count);
    first=[self begin];first.custom=[NSURL fileURLWithPath:@"/custom.icc"];
    [self pair:sample(YES)];assert([first.writes isEqual:@[@(FixProfile)]]);
    first=[self begin];first.sidecar=[NSSet setWithObject:@1];changed=sample(NO);changed.hdr=@NO;
    [self pair:changed];assert([first.writes isEqual:@[@(FixHDR)]]);
    for(int i=0;i<12;i++){
        first=[self begin];changed=sample(YES);changed.hdr=@NO;
        switch(i){
            case 0:changed.uuid=@"different";break;
            case 1:changed.screen=82;break;
            case 2:changed.otherScreens=[NSSet setWithObject:@2];break;
            case 3:_locked=YES;break;
            case 4:_plan.asleep=true;break;
            case 5:changed=nil;break;
            case 6:_ignoreMain=YES;break;
            case 7:self.editing=YES;break;
            case 8:changed.sidecar=NSSet.set;break;
            case 9:_deadline=0;break;
            case 10:self.reading=sample(YES);[self verifyDisplay];break;
            case 11:[self cancelProtection];break;
        }
        [self pair:changed];
        assert(!first.writes.count&&!_baseline);
        self.editing=NO;_locked=_ignoreMain=NO;_plan.asleep=false;
    }
    _tryingPrimary=YES;[self protectChange:NO];assert(!_baseline);
    puts("PASS snapshot chaining, attach/detach, stable HDR on/off, HiDPI, profiles, single attempt and cancellation");
}
- (void)testNotices {
    FakeDisplay *first=[self begin];_deadline=0;
    [self pair:sample(YES)];assert(!_displayWarning&&!_reviewBefore&&!first.writes.count);
    first=[self begin];_deadline=0;
    FakeDisplay *changed=sample(YES);changed.hdr=@NO;
    self.reading=changed;[self verifyDisplay];
    assert(!_baseline&&!_displayWarning&&_reviewBefore);
    self.reading=sample(YES);[self verifyDisplay];
    assert(!_reviewBefore&&!_displayWarning&&!first.writes.count);
    first=[self begin];[self pair:changed];assert(first.writes.count==1);
    _deadline=0;self.reading=sample(YES);[self verifyDisplay];
    assert(!_reviewBefore&&!_displayWarning&&first.writes.count==1);
    for(int i=0;i<10;i++){
        first=[self begin];_deadline=0;
        self.reading=changed;[self verifyDisplay];assert(_reviewBefore&&!_displayWarning);
        FakeDisplay *next=sample(YES);next.hdr=@NO;self.reading=next;
        switch(i){
            case 0:self.reading=nil;break;
            case 1:next.uuid=@"different";break;
            case 2:next.sidecar=NSSet.set;break;
            case 3:next.hdr=nil;break;
            case 4:_locked=YES;break;
            case 5:_plan.asleep=true;break;
            case 6:_ignoreMain=YES;break;
            case 7:self.editing=YES;break;
            case 8:_soloActive=YES;break;
            case 9:[self cancelProtection];break;
        }
        [self verifyDisplay];assert(!_reviewBefore&&!_displayWarning&&!first.writes.count);
        self.editing=NO;_locked=_ignoreMain=_soloActive=NO;_plan.asleep=false;
    }
    puts("PASS timeout, transient differences, late success, unreadable and cancelled checks stay quiet");
    first=[self begin];_deadline=0;
    changed.mode=@[@1600,@900,@3200,@1800,@60];
    changed.custom=[NSURL fileURLWithPath:@"/custom.icc"];
    [self pair:changed];
    assert(_displayWarning==(FieldResolution|FieldScaling|FieldRefresh|FieldHDR|FieldProfile));
    FakeDisplay *partial=sample(YES);partial.mode=@[@1920,@1080,@3840,@2160,@60];partial.hdr=@NO;
    self.reading=partial;[self verifyDisplay];assert(_displayWarning==(FieldHDR|FieldRefresh));
    self.reading=sample(YES);self.reading.mode=@[@1920,@1080,@3840,@2160,@60];
    self.reading.custom=changed.custom;[self verifyDisplay];assert(_displayWarning==FieldRefresh);
    self.reading=sample(YES);self.reading.mode=@[@1920,@1080,@3840,@2160,@0];
    [self verifyDisplay];assert(!_displayWarning&&!first.writes.count&&!_reviewBefore);
    first=[self begin];_deadline=0;self.reading=changed;[self verifyDisplay];
    self.reading=sample(YES);self.reading.mode=@[@1920,@1080,@3840,@2160,@90];[self verifyDisplay];
    assert(!_displayWarning&&!first.writes.count&&!_reviewBefore);
    puts("PASS stable per-setting warnings shrink on recovery, ignore new edits and unknown rates");
    self.useTimer=YES;first=[self begin];_deadline=0;self.reading=changed;
    [self verifyDisplay];assert(!_baseline&&_displayTimer);
    [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.9]];
    assert(_displayWarning&&_displayTimer);
    self.reading=sample(YES);
    [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:1.6]];
    assert(!_displayWarning&&!_displayTimer&&!_reviewBefore&&!first.writes.count);
    self.useTimer=NO;first=[self begin];_deadline=0;[self pair:changed];
    for(int i=0;i<3;i++)[self verifyDisplay];
    assert(!_reviewChecks&&_displayWarning&&!_displayTimer);self.useTimer=YES;
    self.reading=sample(YES);[self recheckDisplayNotice];
    [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.3]];
    assert(!_displayWarning&&!_displayTimer&&!_reviewBefore&&!first.writes.count);
    puts("PASS read-only timers clear restored settings automatically and on reopening");
}
@end
int main(void){@autoreleasepool{[[SimulatedSwitch new] test];[[SimulatedSwitch new] testNotices];}}
