#pragma once
#import <Foundation/Foundation.h>
// A manually chosen wireless target must never replace the USB auto-connect
// pairing. Store only its Sidecar identifier, never a hardware ID or name.
static NSString *const wirelessPreference=@"SelectedWirelessSidecarID";
static NSString *const wirelessSelection=@"SIDECAR_REFRESH_SELECTION";
static inline NSString *canonicalID(NSString *value){
    if(![value isKindOfClass:NSString.class]||value.length!=36)return nil;
    return [[NSUUID alloc]initWithUUIDString:value].UUIDString;
}
static inline NSString *preferredWiFi(NSUserDefaults *prefs){
    return canonicalID([prefs stringForKey:wirelessPreference])?:canonicalID([prefs stringForKey:@"PairedSidecarID"]);
}
static inline NSDictionary<NSString *,NSString *> *namedPads(NSArray *devices){
    NSMutableDictionary *result=[NSMutableDictionary dictionary];
    for(id device in devices)@try{
        id key=[device valueForKey:@"identifier"];
        id raw=[device valueForKey:@"name"];
        if(![key isKindOfClass:NSUUID.class]||![raw isKindOfClass:NSString.class])continue;
        NSString *name=[[[raw componentsSeparatedByCharactersInSet:NSCharacterSet.controlCharacterSet]
                         componentsJoinedByString:@" "] stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        if(name.length)result[[key UUIDString]]=name;
    }@catch(id e){continue;}
    return result;
}
