#pragma once
#include <stdbool.h>
#include <stdint.h>

// PadDriver exit code for a USB target visible to discovery but not yet
// available to SidecarRelay (SidecarErrorDomain -200).
enum { USBTargetNotReady=51 };

// An automatic request is consumed once. There is no "not connected -> connect"
// polling loop: deliberately closing Sidecar must be respected.
typedef struct {
    uint64_t cable;
    unsigned retries;
    bool enabled, paused, asleep, wakeWindow, pending;
} ConnectionPolicy;
// A monitor removal can only continue an already authorized USB session.
static inline bool canTransferDesktop(ConnectionPolicy p,bool optIn,bool unlocked,bool sameDevice,
                                      bool wired,uint64_t cable){
    return p.enabled&&!p.paused&&!p.asleep&&!p.wakeWindow&&optIn&&unlocked&&sameDevice&&wired&&
           cable!=0&&p.cable==cable;
}
static inline void planStart(ConnectionPolicy *p){
    p->pending=p->enabled && !p->paused && !p->asleep && p->cable!=0;
}
static inline void setAutomatic(ConnectionPolicy *p, bool enabled){
    p->retries=0;p->enabled=enabled;
    if(enabled)p->paused=false;
    planStart(p);
}
static inline void pauseConnection(ConnectionPolicy *p){
    p->retries=0;p->paused=true;p->pending=false;
}
static inline void userConnect(ConnectionPolicy *p){
    p->retries=0;p->paused=false;p->pending=false;
}
static inline void changeCable(ConnectionPolicy *p, uint64_t tag){
    if(tag==p->cable)return;
    p->retries=0;p->cable=tag;
    if(!tag) {p->pending=false;return;}
    // USB devices can be re-enumerated by the OS during wake.
    if(!p->asleep&&!p->wakeWindow)p->paused=false;
    planStart(p);
}
static inline void sleepNow(ConnectionPolicy *p){
    p->asleep=true;p->pending=false;p->wakeWindow=false;
}
static inline void wakeNow(ConnectionPolicy *p, uint64_t tag){
    p->retries=0;p->asleep=false;p->wakeWindow=true;p->cable=tag;planStart(p);
}
static inline void lostConnection(ConnectionPolicy *p){
    if(p->cable&&!p->asleep&&!p->wakeWindow&&!p->pending)pauseConnection(p);
}
static inline bool requestReady(const ConnectionPolicy *p, bool locked, bool busy){
    return p->pending&&p->enabled&&p->cable&&!p->asleep&&!p->paused&&!locked&&!busy;
}
static inline bool takeRequest(ConnectionPolicy *p, bool locked, bool busy){
    if(!requestReady(p,locked,busy))return false;
    p->pending=false;return true;
}
// One budget per automatic request, even if discovery and session errors
// alternate. Manual requests have no attachment token. Zero means stop.
static inline double scheduleUSBRetry(ConnectionPolicy *p,int code,uint64_t startedOn){
    if(!startedOn || p->cable!=startedOn || !p->enabled || p->pending ||
       p->asleep || p->paused || p->retries>=2)return 0;
    if(code!=USBTargetNotReady && !(code==33 && p->retries==0))return 0;
    p->retries++;p->pending=true;
    return code==USBTargetNotReady && p->retries==1 ? 1.2 : 3.0;
}
