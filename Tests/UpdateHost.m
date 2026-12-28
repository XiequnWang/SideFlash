// Only compiled into throwaway test applications. No Sidecar commands or preferences.
#define main originalSwitch
#import "Source/Switch.m"
#undef main

static void record(NSString *message){
    NSURL *dir=NSBundle.mainBundle.bundleURL.URLByDeletingLastPathComponent;
    NSString *file=[dir URLByAppendingPathComponent:@"events.txt"].path;
    FILE *f=fopen(file.fileSystemRepresentation,"a");
    if(f){fprintf(f,"%s\n",message.UTF8String);fclose(f);}
}
@interface TestHost:PadSwitch
@property BOOL simulatedBusy;
@end
@implementation TestHost
- (BOOL)hasUpdateDesktop {return !self.simulatedBusy;}
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
    record([@"launch " stringByAppendingString:version]);
    if([[NSBundle.mainBundle objectForInfoDictionaryKey:@"SideFlashTestUpdated"] boolValue]){[NSApp terminate:nil];return;}
    self.simulatedBusy=YES;
    [self setupUpdates];
    record(_updates.updater.automaticallyDownloadsUpdates?@"automatic":@"disabled");
}
- (void)updater:(SPUUpdater *)u didFindValidUpdate:(SUAppcastItem *)item {record([@"found " stringByAppendingString:item.versionString]);}
- (void)updater:(SPUUpdater *)u didDownloadUpdate:(SUAppcastItem *)item {record(@"downloaded");}
- (BOOL)updater:(SPUUpdater *)u willInstallUpdateOnQuit:(SUAppcastItem *)item immediateInstallationBlock:(void (^)(void))resume {
    record(@"verified");
    BOOL result=[super updater:u willInstallUpdateOnQuit:item immediateInstallationBlock:resume];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if(self->_pendingUpdate)record(@"held while busy");
        self.simulatedBusy=NO;
    });
    return result;
}
- (void)updaterWillRelaunchApplication:(SPUUpdater *)u {
    record(@"restart");
    [super updaterWillRelaunchApplication:u];
}
- (void)updater:(SPUUpdater *)u didFinishUpdateCycleForUpdateCheck:(SPUUpdateCheck)check error:(NSError *)error {
    [super updater:u didFinishUpdateCycleForUpdateCheck:check error:error];
    record([NSString stringWithFormat:@"finished %ld %@",(long)error.code,error.localizedDescription?:@""]);
    if(error)[NSApp terminate:nil];
}
@end
int main(void){@autoreleasepool{
    signal(SIGPIPE,SIG_IGN);
    NSApplication *a=NSApplication.sharedApplication;
    [a setActivationPolicy:NSApplicationActivationPolicyAccessory];
    __attribute__((objc_precise_lifetime)) TestHost *host=[TestHost new];a.delegate=host;
    [a run];
    return 0;
}}
