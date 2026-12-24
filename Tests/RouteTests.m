#import "Source/DisplayName.h"
#include "Source/RoutePolicy.h"
#include <assert.h>
int main(void){@autoreleasepool{
    assert([screenLabel(@"en-CN",120) isEqual:@"SideFlash · 120 Hz"]);
    assert([screenLabel(@"zh-Hans-CN",120) isEqual:@"SideFlash · 120 Hz"]);
    assert([screenLabel(@"zh-CN",602) hasSuffix:@"主屏"]);
    for(int wired=0;wired<2;wired++){
        LinkType from=wired?LinkWired:LinkWireless,to=wired?LinkWireless:LinkWired;
        RouteChange c=routeChange(from,wired,!wired,true,10);
        assert(c.to==to&&!c.attempted);
        assert(!routeChange(from,wired,wired,true,10).to);
        assert(!routeChange(from,wired,!wired,false,10).to);
        assert(!routeChange(LinkUnknown,wired,!wired,true,10).to);
        assert(routeAction(c,10.3,true,!wired,false,false,false,LinkUnknown)==RouteWait);
        assert(routeAction(c,11,true,!wired,false,false,false,LinkUnknown)==RouteConnect);
        c.attempted=true;
        assert(routeAction(c,12,true,!wired,false,false,false,LinkUnknown)==RouteWait);
        assert(routeAction(c,12,true,!wired,true,true,true,to)==RouteAttach);
        assert(routeAction(c,12,true,!wired,true,true,false,to)==RouteWait);
        assert(routeAction(c,12,true,!wired,false,true,true,to)==RouteStop);
        assert(routeAction(c,12,false,!wired,true,true,true,to)==RouteStop);
        assert(routeAction(c,12,true,wired,true,true,true,to)==RouteStop);
        assert(routeAction(c,20,true,!wired,true,true,true,to)==RouteStop);
    }
    puts("PASS both cable directions, timeout, one repair, no duplicate requests, matching device, cancellation and system localization");
    return 0;
}}
