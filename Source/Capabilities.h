#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef enum { LinkUnknown, LinkWired, LinkWireless } LinkType;
static inline bool placeholderDisplay(uint32_t vendor,uint32_t model){
    return (vendor==UINT32_MAX && model==0) || (vendor==0x756e6b6e && model==0x76697274);
}
static inline bool mayBootstrap(bool enabled,bool paired,bool unlocked,bool oneUSB,bool padOnline,bool otherScreen){
    return enabled && paired && unlocked && oneUSB && !padOnline && !otherScreen;
}
static inline bool allowUSBMeter(LinkType link,bool hasCable,bool solo,bool confirmedPrimary){
    return link==LinkWired && hasCable && (!solo||confirmedPrimary);
}
// WindowServer can restore a saved mirror while the new virtual screen
// is being published. Only accept the exact ID created by the current owner.
typedef enum { MirrorConflict, MirrorCreate, MirrorReuse } MirrorDecision;
static inline MirrorDecision desktopMirrorDecision(uint32_t created, uint32_t padMirrors,
                                                  bool mainMirrored, bool padInSet,
                                                  bool sourceInSet, bool sourceIsFollower,
                                                  bool extraFollower){
    if(!created||mainMirrored||sourceIsFollower||extraFollower)return MirrorConflict;
    if(padMirrors)return padMirrors==created&&padInSet&&sourceInSet?MirrorReuse:MirrorConflict;
    return (padInSet||sourceInSet)?MirrorConflict:MirrorCreate;
}
// The host owns the virtual display, the child owns the temporary mirror.
// Stop on *any* evidence that this is no longer the single-display setup.
typedef enum { SoloRelease, SoloConfirm, SoloKeep } SoloDecision;
static inline SoloDecision soloDecision(bool cableMatches, bool topologyOK, bool sessionOpen,
                                        bool approved, double seconds){
    if(!cableMatches || !topologyOK || !sessionOpen)return SoloRelease;
    if(approved)return SoloKeep;
    return seconds>=20 ? SoloRelease : SoloConfirm;
}
static inline bool soloMirrorTarget(bool ours, bool sourceIsMain, bool separateScreen,
                                    bool padOnline, bool mirrorMatches, bool validMode){
    return ours && sourceIsMain && !separateScreen && padOnline && mirrorMatches && validMode;
}
