// The virtual display and the temporary mirror belong to short-lived processes.
// Pipe EOF handles menu exit, force-quit of the controller, and normal switch-off.
#import "Display.h"
#import "MainDisplay.h"
#import "Virtual.h"
#import "Scale.h"
#import "Placement.h"
#include "USB.h"
#import "Stream.h"
#include <poll.h>
#include <errno.h>

static volatile sig_atomic_t exitRequested;
static void stopHandler(int sig){ exitRequested=1; }
static BOOL stopped(void) {
    struct pollfd input = { STDIN_FILENO, POLLIN, 0 };
    return exitRequested || getppid()==1 || poll(&input,1,0)>0;
}
#include "Connect.h"
#include "Wireless.h"
#include "Bootstrap.h"
static BOOL validPad(void){
    return pad && pad!=primary && CGMainDisplayID()==primary && displays(NO)==pad && CGDisplayIsOnline(pad);
}
static BOOL ours(void){
    return source && source!=primary && source!=pad && CGDisplayIsOnline(source) &&
           CGDisplayVendorNumber(source)==1439 && CGDisplayModelNumber(source)==120;
}
static BOOL pairValid(void){
    return validPad() && ours() && CGDisplayMirrorsDisplay(pad)==source && !CGDisplayIsInMirrorSet(primary);
}
static CGError commitDisplayChange(CGConfigureOption scope,CGError (^operation)(CGDisplayConfigRef)){
    CGDisplayConfigRef conf=NULL;
    CGError e=CGBeginDisplayConfiguration(&conf);
    if(e)return e;
    e=operation(conf);
    if(e){ CGCancelDisplayConfiguration(conf);return e; }
    CGDisplayFadeReservationToken token=kCGDisplayFadeReservationInvalidToken;
    if(primary==CGMainDisplayID()&&unlockedConsole())CGAcquireDisplayFadeReservation(1.0,&token);
    CGError result=CGCompleteDisplayConfiguration(conf,scope);
    if(token)CGReleaseDisplayFadeReservation(token);
    return result;
}
static CGError apply(CGError (^operation)(CGDisplayConfigRef)){
    return commitDisplayChange(kCGConfigureForAppOnly,operation);
}
static void undoMirror(void){
    if(ours()&&CGDisplayIsOnline(pad)&&CGDisplayMirrorsDisplay(pad)==source && !CGDisplayIsMain(pad)) {
        apply(^CGError(CGDisplayConfigRef c){ return CGConfigureDisplayMirrorOfDisplay(c,pad,kCGNullDirectDisplay); });
        for(int i=0;i<13&&CGDisplayMirrorsDisplay(pad)==source;i++)spin(.05);
    }
}
// A headless CoreGraphics helper may otherwise keep a stale snapshot for
// its entire lifetime. Track actual removal, including a fast USB replug.
#include <stdatomic.h>
static atomic_bool mirrorRemoved;
static void changedOutput(CGDirectDisplayID display, CGDisplayChangeSummaryFlags flags, void *context) {
    if ((flags & kCGDisplayRemoveFlag) && (display == pad || display == source))
        atomic_store(&mirrorRemoved, true);
}
#include "SoloMirror.h"
static MirrorDecision desktopMirrorState(void){
    ScreenID ids[32];uint32_t count=0;
    if(!validPad()||!ours()||!modeIsGood(source)||
       CGGetOnlineDisplayList(32,ids,&count)!=kCGErrorSuccess||count>=32)return MirrorConflict;
    BOOL extra=NO;
    for(unsigned i=0;i<count;i++){
        if(ids[i]!=pad&&ids[i]!=source&&CGDisplayMirrorsDisplay(ids[i])==source)extra=YES;
    }
    return desktopMirrorDecision(source,CGDisplayMirrorsDisplay(pad),CGDisplayIsInMirrorSet(primary),
        CGDisplayIsInMirrorSet(pad),CGDisplayIsInMirrorSet(source),CGDisplayMirrorsDisplay(source)!=0,extra);
}
static int mirror(CGRect connected){
    CGDisplayRegisterReconfigurationCallback(changedOutput, NULL);
    for(int i=0;i<16 && !stopped() && !modeIsGood(source);i++)spin(.05);
    if(stopped())return 11;
    MirrorDecision plan=desktopMirrorState();
    if(plan==MirrorConflict)return 11;
    BOOL created=NO;
    if(plan==MirrorCreate){
        CGError result=apply(^CGError(CGDisplayConfigRef c){return CGConfigureDisplayMirrorOfDisplay(c,pad,source);});
        if(result&&desktopMirrorState()!=MirrorReuse)return 12;
        created=result==kCGErrorSuccess;
    }
    int rc=0;
    @try{
        spin(.12);
        for(int i=0;i<16&&!stopped()&&(!pairValid()||!modeIsGood(source));i++)spin(.05);
        if(!pairValid()||!modeIsGood(source))return 13;
        NSUserDefaults *prefs=[[NSUserDefaults alloc] initWithSuiteName:@"local.sidecar.refreshswitch"];
        CGPoint native=connected.origin, fallback=native;
        NSString *key=placementKey(native);
        if(key)projectOrigin(CGDisplayBounds(primary),connected,CGSizeMake(layout.width,layout.height),&fallback);
        CGPoint anchor=rememberedOrigin(prefs,key,fallback);
        // macOS rejects a combined mirror, origin and mode change.
        if(!CGPointEqualToPoint(anchor,CGDisplayBounds(source).origin)){
            CGError originError=apply(^CGError(CGDisplayConfigRef c){return CGConfigureDisplayOrigin(c,source,anchor.x,anchor.y);});
            spin(.55);
            if((originError || !CGPointEqualToPoint(anchor,CGDisplayBounds(source).origin)) &&
               !CGPointEqualToPoint(anchor,fallback) && pairValid()){
                [prefs removeObjectForKey:@"MirrorPosition"];
                anchor=fallback;
                if(apply(^CGError(CGDisplayConfigRef c){return CGConfigureDisplayOrigin(c,source,fallback.x,fallback.y);}))return 14;
                spin(.55);
            }
        }
        if(!pairValid()||!modeIsGood(source)||!CGPointEqualToPoint(anchor,CGDisplayBounds(source).origin))return 14;
        if(!stopped()) {
            puts("READY");fflush(stdout);
            unsigned missing=0,moved=0;
            CGPoint candidate=anchor;
            while(!stopped()){
                @autoreleasepool{
                    if(atomic_load(&mirrorRemoved)){rc=15;break;}
                    // WindowServer can promote the existing mirror source after
                    // unplug. Keep it alive and never save its temporary origin.
                    if(CGMainDisplayID()==source&&standardSource(source)&&soloPair(YES)){
                        uint64_t cable=soleUSBPad();
                        if(cable&&unlockedConsole()&&primaryEnabled(prefs)&&![prefs boolForKey:@"DisableUSBAutoJoin"]){
                            rc=mirrorPrimary(cable,YES);
                            break;
                        }
                    }
                    if(!pairValid()||!modeIsGood(source)){
                        if(++missing>=3){rc=15;break;}
                    } else {
                        missing=0;
                        // Only persist a new location after the drag has settled.
                        CGPoint now=CGDisplayBounds(source).origin;
                        if(CGPointEqualToPoint(now,anchor))moved=0;
                        else if(!CGPointEqualToPoint(now,candidate)){candidate=now;moved=1;}
                        else if(moved && ++moved==4){
                            if(key && [key isEqual:placementKey(native)])saveOrigin(prefs,key,now);
                            moved=0;anchor=now;
                        }
                    }
                    struct pollfd f={STDIN_FILENO,POLLIN,0};
                    if(poll(&f,1,360)>0)break;
                    spin(.02);
                }
            }
        }
    }@finally{
        // Do not undo a pair restored by macOS. Releasing our own virtual
        // display will return that iPad to its native Sidecar desktop.
        if(created)undoMirror();
    }
    return rc;
}
#include "MirrorOwner.h"
#include "NativeLayout.h"
static int attach(CGRect connected, const char *exe){
    if(stopped())return 0;
    pad=displays(NO);
    if(!validPad() || CGDisplayIsInMirrorSet(pad)||CGDisplayIsInMirrorSet(primary))return 2;
    layout=preferredGeometry(pad);
    if(!layout.scale)return 17;
    prepareNativeLayout(connected);
    if(stopped())return 0;
    if(!validPad()||CGDisplayIsInMirrorSet(pad)||CGDisplayIsInMirrorSet(primary))return 2;
    connected=CGDisplayBounds(pad);
    if(CGRectIsEmpty(connected))return 2;
    CGDisplayFadeReservationToken token=kCGDisplayFadeReservationInvalidToken;
    if(unlockedConsole())CGAcquireDisplayFadeReservation(1.5,&token);
    @try{if(!makeSource() || !ours())return 10;}
    @finally{if(token)CGReleaseDisplayFadeReservation(token);}
    if(stopped())return 0;
    return holdMirror(connected,exe);
}
static int run(const char *exe){
    primary=CGMainDisplayID();pad=displays(NO);
    if(!pad)return 1;
    if(soleDisplay()||!validPad()||CGDisplayIsInMirrorSet(pad)||CGDisplayIsInMirrorSet(primary))return 2;
    CGRect old=CGDisplayBounds(pad);
    if(CGRectIsEmpty(old))return 2;
    // Mirror ownership is independent from the Sidecar session. Releasing
    // the virtual display must never issue a second Sidecar connection.
    @try {return attach(old,exe);}
    @finally {
        releaseSource();
    }
}
int main(int argc,const char **argv){@autoreleasepool{
    signal(SIGPIPE,SIG_IGN);signal(SIGTERM,stopHandler);signal(SIGINT,stopHandler);
    @try {
        if(argc==5&&!strcmp(argv[1],"restore-hdr")){
            alarm(2);
            MainDisplayState *now=MainDisplayState.read;
            DisplayFunctions f=displayFunctions();
            NSUserDefaults *prefs=[[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
            if([prefs boolForKey:@"DisableMainProtection"]||!now.hdr||!f.set||
               now.screen!=strtoul(argv[2],NULL,10)||![now.uuid isEqual:[NSString stringWithUTF8String:argv[3]]]||
               (strcmp(argv[4],"1")&&strcmp(argv[4],"0"))||getppid()==1)return 39;
            BOOL target=!strcmp(argv[4],"1");
            if(now.hdr.boolValue!=target)f.set(now.screen,target);
            return 0;
        }
        if(argc==2&&!strcmp(argv[1],"connect-primary"))return startSolo(argv[0]);
        if(argc==8&&!strcmp(argv[1],"mirror-primary")){
            source=atoi(argv[2]);pad=atoi(argv[3]);
            size_t w=atoi(argv[5]),h=atoi(argv[6]),scale=atoi(argv[7]);
            layout=geometry(w,h,w*scale,h*scale);
            return mirrorPrimary(strtoull(argv[4],NULL,10),NO);
        }
        if(argc==4&&!strcmp(argv[1],"attach-known")){
            ScreenID setup=atoi(argv[3]);
            if(!setup||!CGDisplayIsOnline(setup)||otherDesktop(setup)||CGDisplayVendorNumber(setup)!=1439||
               CGDisplayModelNumber(setup)!=602)return 37;
            uint64_t tag=strtoull(argv[2],NULL,10);
            if(!tag||tag!=soleUSBPad()||!unlockedConsole())return 35;
            int rc=wireSession(NO,NO,tag);
            if(rc)return rc;
            ScreenID d=displays(NO);Geometry g=preferredGeometry(d);
            printf("%u %zu %zu %zu\n",d,g.width,g.height,g.scale);fflush(stdout);return 0;
        }
        if(argc==2 && !strcmp(argv[1],"connect-wifi"))return wirelessSession(NO,NO);
        if(argc==2 && !strcmp(argv[1],"disconnect-unplugged"))return disconnectOnUnplug();
        if(argc==2 && !strcmp(argv[1],"disconnect-wifi"))return wirelessSession(YES,NO);
        if(argc==2 && !strcmp(argv[1],"resume-wifi"))return wirelessSession(NO,YES);
        BOOL retryUSB=argc==3&&!strcmp(argv[1],"retry-usb");
        if(retryUSB||(argc==2&&!strcmp(argv[1],"resume-usb"))){
            NSString *expected=canonicalID(NSProcessInfo.processInfo.environment[wirelessSelection]);
            if(!expected||![expected isEqual:[scaleStore() stringForKey:targetKey]]||!unlockedConsole()||soleDisplay())return 35;
            if(!retryUSB)return wireSession(NO,NO,0);
            uint64_t tag=strtoull(argv[2],NULL,10);
            if(!tag||tag!=soleUSBPad())return 35;
            return wireSession(NO,NO,tag);
        }
        if(argc==2 && !strcmp(argv[1],"connect-usb"))return wireSession(NO,NO,0);
        if(argc==2 && !strcmp(argv[1],"check-usb"))return wireSession(NO,YES,0);
        if(argc==2 && !strcmp(argv[1],"disconnect-usb"))return wireSession(YES,NO,0);
        if(argc==12&&!strcmp(argv[1],"mirror")){
            size_t w=atoi(argv[7]), h=atoi(argv[8]), scale=atoi(argv[9]);
            layout=geometry(w,h,w*scale,h*scale);
            if(!layout.scale)return 17;
            source=atoi(argv[2]);pad=atoi(argv[3]);primary=atoi(argv[4]);
            return mirror(CGRectMake(atoi(argv[5]),atoi(argv[6]),atoi(argv[10]),atoi(argv[11])));
        }
        if(argc!=2||strcmp(argv[1],"standard"))return 22;
        return run(argv[0]);
    }@catch(NSException *e){return 21;}
}}
