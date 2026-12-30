#include "Source/Capabilities.h"
#include "Source/Geometry.h"
#include "Source/Arrangement.h"
#include "Source/FrameStats.h"
#include "Source/ConnectionPolicy.h"
#include <assert.h>

int main(void){
    Geometry examples[]={{1366,1024,2},{1194,834,2},{1210,834,2},{1376,1032,2},
                         {1024,1366,2},{1280,960,1},{1140,856,2}};
    for(unsigned i=0;i<sizeof(examples)/sizeof(*examples);i++){
        Geometry g=examples[i];
        assert(sameGeometry(g,geometry(g.width,g.height,g.width*g.scale,g.height*g.scale)));
    }
    assert(!geometry(1194,834,2388,1670).scale && !geometry(0,0,0,0).scale);
    assert(!geometry(1024,768,2048,768).scale && !geometry(999999,888,999999,888).scale);
    assert(!sameGeometry(examples[0],examples[4]));
    puts("PASS 1x / 2x scaling, portrait, landscape, mismatched modes");

    CGRect main=CGRectMake(0,0,1920,1080);
    assert(sharesDisplayEdge(main,CGRectMake(1920,389,1366,1024)));
    assert(sharesDisplayEdge(main,CGRectMake(-1366,0,1366,1024)));
    assert(sharesDisplayEdge(main,CGRectMake(70,-1024,1366,1024)));
    assert(!sharesDisplayEdge(main,CGRectMake(100,100,1366,1024)));
    assert(!sharesDisplayEdge(main,CGRectMake(1921,389,1366,1024)));
    assert(!sharesDisplayEdge(main,CGRectMake(1920,1080,1366,1024)));
    puts("PASS position safety, left/right/above, reject gaps, overlap and corner-only");
    CGPoint projected;
    CGSize native=CGSizeMake(1314,985),fast=CGSizeMake(1366,1024);
    CGPoint starts[]={{-1366,378},{1920,-20},{167,-1024},{-150,1080}};
    CGPoint wants[]={{-1314,378},{1920,-20},{167,-985},{-150,1080}};
    for(int i=0;i<4;i++){
        assert(projectOrigin(main,(CGRect){starts[i],fast},native,&projected));
        assert(CGPointEqualToPoint(projected,wants[i]));
        assert(projectOrigin(main,(CGRect){wants[i],native},fast,&projected));
        assert(CGPointEqualToPoint(projected,starts[i]));
    }
    assert(!projectOrigin(main,CGRectMake(-1366,-955,1366,1024),native,&projected));
    assert(!projectOrigin(main,CGRectMake(0,0,1366,1024),native,&projected));
    assert(!projectOrigin(main,CGRectMake(1921,120,1366,1024),native,&projected));
    assert(!projectOrigin(main,CGRectMake(NAN,0,1366,1024),native,&projected));
    puts("PASS edge projection through different native/virtual sizes on all sides, invalid placements rejected");
    FrameStats s={0};
    const char *a="avconferenced recent frames: enqueued: 720, displayed: 667";
    const char *b="avconferenced recent frames: enqueued: 721, displayed: 669";
    assert(!addCounters(&s,"other recent frames: enqueued: 720, displayed: 670",5));
    assert(!addCounters(&s,"avconferenced recent frames: enqueued: 5, displayed: 6",7));
    assert(!s.last);
    assert(!addCounters(&s,a,10));
    assert(!addCounters(&s,a,16));
    assert(!addCounters(&s,b,16.02));
    assert(addCounters(&s,b,22.006615));
    assert(s.enqueued==1441 && s.displayed==1336 && s.intervals==2);
    assert(fabs(s.displayed/s.seconds-111.27)<.01);
    assert(!addCounters(&s,a,50) && s.intervals==0);
    assert(!addCounters(&s,b,51) && !s.seconds);
    puts("PASS baseline, duplicate, invalid and incomplete counts, USB sample replay");

    ConnectionPolicy p={.cable=83,.enabled=true};
    assert(!scheduleUSBRetry(&p,34,83));
    assert(!scheduleUSBRetry(&p,33,82));
    assert(scheduleUSBRetry(&p,33,83)==3.0);
    assert(!takeRequest(&p,true,false));
    assert(takeRequest(&p,false,false));
    assert(!scheduleUSBRetry(&p,33,83));
    assert(scheduleUSBRetry(&p,USBTargetNotReady,83)==3.0);
    assert(takeRequest(&p,false,false)&&!scheduleUSBRetry(&p,USBTargetNotReady,83));
    pauseConnection(&p);assert(!scheduleUSBRetry(&p,33,83));
    sleepNow(&p);wakeNow(&p,84);
    assert(!p.pending && p.paused);
    puts("PASS one discovery retry, no repeat on refusal, pause and changed cable");
    p=(ConnectionPolicy){.cable=83,.enabled=true};
    assert(!scheduleUSBRetry(&p,USBTargetNotReady,0));
    assert(!scheduleUSBRetry(&p,USBTargetNotReady,82));
    assert(scheduleUSBRetry(&p,USBTargetNotReady,83)==1.2);
    assert(!scheduleUSBRetry(&p,USBTargetNotReady,83)&&p.retries==1);
    assert(takeRequest(&p,false,false)&&scheduleUSBRetry(&p,USBTargetNotReady,83)==3.0);
    assert(takeRequest(&p,false,false)&&!scheduleUSBRetry(&p,USBTargetNotReady,83));
    assert(!p.pending);
    changeCable(&p,84);assert(takeRequest(&p,false,false)&&p.retries==0);
    pauseConnection(&p);assert(!scheduleUSBRetry(&p,USBTargetNotReady,84));
    userConnect(&p);sleepNow(&p);assert(!scheduleUSBRetry(&p,USBTargetNotReady,84));
    wakeNow(&p,84);setAutomatic(&p,false);assert(!scheduleUSBRetry(&p,USBTargetNotReady,84));
    puts("PASS USB retry delays, two-retry cap, shared budget, pause, sleep, opt-out and replug");
    for(int i=0;i<64;i++){
        assert(mayBootstrap(i&1,i&2,i&4,i&8,i&16,i&32)==(i==15));
    }
    ConnectionPolicy active={.enabled=true,.cable=71};
    for(unsigned i=0;i<16;i++)
        assert(canTransferDesktop(active,i&1,i&2,i&4,i&8,71)==(i==15));
    assert(!canTransferDesktop(active,1,1,1,1,72)&&!canTransferDesktop(active,1,1,1,1,0));
    active.asleep=true;assert(!canTransferDesktop(active,1,1,1,1,71));
    active.asleep=false;active.wakeWindow=true;assert(!canTransferDesktop(active,1,1,1,1,71));
    active.wakeWindow=false;pauseConnection(&active);assert(!canTransferDesktop(active,1,1,1,1,71));
    setAutomatic(&active,false);assert(!canTransferDesktop(active,1,1,1,1,71));
    puts("PASS monitor removal only for opted-in active paired USB, awake and unlocked");
    assert(placeholderDisplay(0x756e6b6e,0x76697274)&&placeholderDisplay(UINT32_MAX,0));
    assert(!placeholderDisplay(0x6161706c,0x69506164)&&!placeholderDisplay(1439,120));
    assert(allowUSBMeter(LinkWired,true,false,false)&&!allowUSBMeter(LinkWireless,true,false,false));
    assert(!allowUSBMeter(LinkUnknown,true,false,false)&&!allowUSBMeter(LinkWired,true,true,false));
    assert(!allowUSBMeter(LinkWired,false,false,false));
    assert(allowUSBMeter(LinkWired,true,true,true));
    assert(!allowUSBMeter(LinkWireless,true,true,true)&&!allowUSBMeter(LinkWired,false,true,true));
    puts("PASS USB FPS on confirmed virtual primary only, rejects wireless and missing cable");
    puts("PASS 64 bootstrap combinations, placeholder displays, USB gates");
    for(int mask=0;mask<32;mask++){
        for(int target=0;target<3;target++){
            MirrorDecision plan=desktopMirrorDecision(1,target,mask&1,mask&2,mask&4,mask&8,mask&16);
            MirrorDecision expected=mask==0&&target==0?MirrorCreate:
                mask==6&&target==1?MirrorReuse:MirrorConflict;
            assert(plan==expected);
        }
    }
    assert(desktopMirrorDecision(0,0,0,0,0,0,0)==MirrorConflict);
    puts("PASS adopt only the owned pair, reject mirrored main, unrelated source and additional followers");
    for(int inputs=0;inputs<64;inputs++){
        assert(soloMirrorTarget(inputs&1,inputs&2,inputs&4,inputs&8,inputs&16,inputs&32)==(inputs==59));
    }
    for(int inputs=0;inputs<16;inputs++){
        bool cable=inputs&1,topology=inputs&2,alive=inputs&4,ok=inputs&8;
        SoloDecision before=soloDecision(cable,topology,alive,ok,5);
        SoloDecision after=soloDecision(cable,topology,alive,ok,21);
        assert(before==(inputs==15?SoloKeep:inputs==7?SoloConfirm:SoloRelease));
        assert(after==(inputs==15?SoloKeep:SoloRelease));
    }
    puts("PASS virtual primary rejects other monitors, missing USB, wrong mirror, timeout and closed controller");
    return 0;
}
