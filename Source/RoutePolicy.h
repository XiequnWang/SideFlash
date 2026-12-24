#pragma once
#include "Capabilities.h"
// Only a recent cable edge on a running, paired desktop can authorize a
// repair. Physical unplug and display removal arrive in either order.
typedef struct {
    LinkType from, to;
    double edge;
    bool attempted;
} RouteChange;
static inline RouteChange routeChange(LinkType live, bool oldUSB, bool newUSB, bool eligible, double now){
    if(!eligible||oldUSB==newUSB||live==LinkUnknown)return (RouteChange){0};
    if((live==LinkWired)!=oldUSB)return (RouteChange){0};
    return (RouteChange){live,newUSB?LinkWired:LinkWireless,now,false};
}
typedef enum {RouteStop, RouteWait, RouteAttach, RouteConnect} RouteAction;
static inline RouteAction routeAction(RouteChange c,double now,bool valid,bool cable,bool sameDevice,
                                      bool connected,bool display,LinkType actual){
    if(!valid||!c.to||now<c.edge||now-c.edge>9||cable!=(c.to==LinkWired))return RouteStop;
    if(connected&&!sameDevice)return RouteStop;
    if(display||connected)return display&&connected&&actual==c.to?RouteAttach:RouteWait;
    // Let the OS complete an in-place change first. Send at most one
    // connection request per physical transition, never poll-reconnect.
    return c.attempted||now-c.edge<.65?RouteWait:RouteConnect;
}
