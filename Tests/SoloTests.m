// Exercise real prompts, preferences and acknowledgement pipes with no
// display changes. Each controller is new, as on separate app launches.
#define main originalSwitch
#include "Source/Switch.m"
#undef main
#include <assert.h>

static NSString *const firstPad=@"52A00C63-1790-4DED-BD56-44C20FECE98B";
static NSString *const otherPad=@"79B6B898-118C-4822-8B58-CFBCA8EF83AF";
static NSString *const savedKey=@"ConfirmedSoloSidecarID";
@interface SoloTrial : PadSwitch
@property(strong) NSUserDefaults *store;
@property(copy) NSString *device;
@property LinkType link;
@property uint64_t cable;
@property(strong) NSPipe *pipe;
@property int prompts;
@end
@implementation SoloTrial
- (NSUserDefaults *)soloPreferences {return self.store;}
- (NSString *)primaryDeviceOnCable:(uint64_t *)cable {*cable=self.cable;return self.device;}
- (LinkType)panelTransport {return self.link;}
- (void)presentPrimaryConfirmation {
    self.prompts++;
    assert(_confirmPanel&&_confirmTimer.valid);
    for(NSView *view in _confirmPanel.contentView.subviews){
        if(![view isKindOfClass:NSTextField.class])continue;
        NSTextField *field=(NSTextField *)view;
        assert([field sizeThatFits:NSMakeSize(NSWidth(view.frame),1000)].height<=NSHeight(view.frame));
    }
}
- (instancetype)initWithStore:(NSUserDefaults *)store {
    if((self=[super init])){
        self.store=store;self.device=firstPad;self.link=LinkWired;self.cable=52;
        _plan=(ConnectionPolicy){.enabled=true,.cable=52};
        self.phase=Live;self.current=Standard;_tryingPrimary=YES;_soloActive=YES;
        _allowSolo=YES;self.pipe=NSPipe.pipe;self.control=self.pipe.fileHandleForWriting;
    }
    return self;
}
- (void)expectKept:(BOOL)kept {
    assert(!_confirmPanel&&!_confirmTimer&&_primaryKept==kept);
    assert(!kept||(_keptCable==_plan.cable&&self.phase==Live));
    [self.control closeFile];
    NSData *sent=[self.pipe.fileHandleForReading readDataToEndOfFile];
    assert([sent isEqual:[(kept?@"K":@"") dataUsingEncoding:NSASCIIStringEncoding]]);
}
- (void)firstUse {
    [self confirmPrimary];assert(self.prompts==1&&![self remembersPrimary]);
    assert(![self.store objectForKey:savedKey]);
    [self keepPrimary:nil];[self confirmPrimary];[self expectKept:YES];
    assert([self remembersPrimary]&&[[self.store stringForKey:savedKey] isEqual:firstPad]);
}
- (void)nextUse {
    self.cable=_plan.cable=88;
    [self confirmPrimary];[self confirmPrimary];assert(self.prompts==0);
    [self expectKept:YES];
    assert(soloDecision(YES,YES,YES,_primaryKept,60)==SoloKeep);
    assert(soloDecision(NO,YES,YES,_primaryKept,60)==SoloRelease);
    assert(soloDecision(YES,NO,YES,_primaryKept,60)==SoloRelease);
}
- (void)reject:(int)scenario {
    [self confirmPrimary];assert(self.prompts==1);
    if(scenario==0)[self revertPrimary:nil];
    if(scenario==1){_confirmDeadline=0;[_confirmTimer fire];}
    if(scenario==2){_confirmDeadline=0;[self keepPrimary:nil];}
    if(scenario==3){[self.control closeFile];[self keepPrimary:nil];}
    [self expectKept:NO];assert(![self.store objectForKey:savedKey]);
}
- (void)unverified:(int)scenario {
    switch(scenario){
        case 0:self.device=otherPad;break;
        case 1:self.device=nil;break;
        case 2:self.link=LinkWireless;break;
        case 3:self.cable=0;break;
        case 4:self.cable=10;break;
        case 5:_plan.paused=YES;break;
        case 6:_plan.enabled=NO;break;
        case 7:self.link=LinkUnknown;break;
    }
    [self confirmPrimary];
    for(int i=0;i<4&&!self.prompts;i++)[_confirmTimer fire];
    assert(self.prompts==1&&!_primaryKept);
    [self revertPrimary:nil];[self expectKept:NO];
}
- (void)forget {
    _tryingPrimary=NO;_soloActive=NO;self.phase=Idle;
    NSSwitch *choice=NSSwitch.new;choice.state=NSControlStateValueOff;
    [self soloChange:choice];assert(![self.store objectForKey:savedKey]);
    choice.state=NSControlStateValueOn;[self soloChange:choice];assert(![self remembersPrimary]);
}
@end
int main(void){@autoreleasepool{
    [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyProhibited];
    [NSApp finishLaunching];
    NSString *domain=[@"test.sideflash.solo." stringByAppendingString:NSUUID.UUID.UUIDString];
    NSUserDefaults *store=[[NSUserDefaults alloc]initWithSuiteName:domain];
    [store setObject:firstPad.lowercaseString forKey:@"PairedSidecarID"];
    [store setObject:otherPad forKey:@"SelectedWirelessSidecarID"];
    for(int i=0;i<4;i++)[[[SoloTrial alloc]initWithStore:store] reject:i];
    SoloTrial *swapped=[[SoloTrial alloc]initWithStore:store];
    [swapped confirmPrimary];swapped.device=otherPad;[swapped keepPrimary:nil];
    [swapped expectKept:YES];assert(![store objectForKey:savedKey]);
    SoloTrial *unknown=[[SoloTrial alloc]initWithStore:store];
    unknown.device=nil;[unknown confirmPrimary];spin(1.15);assert(unknown.prompts==1);
    [unknown keepPrimary:nil];[unknown expectKept:YES];assert(![store objectForKey:savedKey]);
    puts("PASS cancellation, timeout, late click, failed acknowledgement and changed device never persist approval");
    showEnglish=YES;
    [[[SoloTrial alloc]initWithStore:store] firstUse];[store synchronize];
    store=[[NSUserDefaults alloc]initWithSuiteName:domain];
    [[[SoloTrial alloc]initWithStore:store] nextUse];
    SoloTrial *slow=[[SoloTrial alloc]initWithStore:store];
    slow.device=nil;[slow confirmPrimary];slow.device=firstPad;spin(.55);
    assert(!slow.prompts);[slow expectKept:YES];
    puts("PASS first confirmation remembered across launches, new USB attachment and delayed identity, no second countdown");
    for(int i=0;i<8;i++)[[[SoloTrial alloc]initWithStore:store] unverified:i];
    [store setObject:otherPad forKey:@"PairedSidecarID"];
    SoloTrial *changed=[[SoloTrial alloc]initWithStore:store];
    changed.device=otherPad;[changed confirmPrimary];assert(changed.prompts==1);
    [changed revertPrimary:nil];[changed expectKept:NO];
    [store setObject:firstPad forKey:@"PairedSidecarID"];
    if(!soleDisplay())[[[SoloTrial alloc]initWithStore:store] forget];
    [store removePersistentDomainForName:domain];
    puts("PASS no automatic keep for other iPads, unknown identity, Wi-Fi, stale cable or paused connections");
    return 0;
}}
