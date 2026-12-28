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
@property BOOL editing;
@end
@implementation SimulatedSwitch
- (MainDisplayState *)readMainDisplay {return self.reading;}
- (BOOL)adjustingDisplays {return self.editing;}
- (void)checkAfter:(double)delay {} // manually advance each sample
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
    [self pair:sample(YES)];assert(first.writes.count==1&&_displayWarning&&!_baseline);
    first=[self begin];first.denied=YES;[self pair:changed];assert(_displayWarning&&!_baseline);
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
@end
int main(void){@autoreleasepool{[[SimulatedSwitch new] test];}}
