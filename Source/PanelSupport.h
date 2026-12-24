#pragma once
#import "Link.h"
#import "Strings.h"

// Sidecar's 60 Hz display mode describes the endpoint, not its physical panel.
// Match known hardware identifiers exactly. New models need explicit review.
// Sources and scope of the model list are documented in docs/Contributing.md.
typedef NS_ENUM(NSInteger, PanelSupport) { PanelUnknown, Panel60, PanelProMotion };
static inline PanelSupport panelForModel(id model) {
    if(![model isKindOfClass:NSString.class]||![model hasPrefix:@"iPad"])return PanelUnknown;
    static NSSet *proMotion,*standard;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        proMotion=[NSSet setWithArray:@[
            @"iPad7,1",@"iPad7,2",@"iPad7,3",@"iPad7,4",
            @"iPad8,1",@"iPad8,2",@"iPad8,3",@"iPad8,4",@"iPad8,5",@"iPad8,6",
            @"iPad8,7",@"iPad8,8",@"iPad8,9",@"iPad8,10",@"iPad8,11",@"iPad8,12",
            @"iPad13,4",@"iPad13,5",@"iPad13,6",@"iPad13,7",@"iPad13,8",@"iPad13,9",@"iPad13,10",@"iPad13,11",
            @"iPad14,3",@"iPad14,4",@"iPad14,5",@"iPad14,6",
            @"iPad16,3",@"iPad16,4",@"iPad16,5",@"iPad16,6",
            @"iPad17,1",@"iPad17,2",@"iPad17,3",@"iPad17,4"
        ]];
        standard=[NSSet setWithArray:@[
            // First-generation Pro, base iPad, mini and Air models with Sidecar.
            @"iPad6,3",@"iPad6,4",@"iPad6,7",@"iPad6,8",
            @"iPad7,5",@"iPad7,6",@"iPad7,11",@"iPad7,12",@"iPad11,6",@"iPad11,7",
            @"iPad12,1",@"iPad12,2",@"iPad13,18",@"iPad13,19",@"iPad15,7",@"iPad15,8",
            @"iPad11,1",@"iPad11,2",@"iPad14,1",@"iPad14,2",@"iPad16,1",@"iPad16,2",
            @"iPad11,3",@"iPad11,4",@"iPad13,1",@"iPad13,2",@"iPad13,16",@"iPad13,17",
            @"iPad14,8",@"iPad14,9",@"iPad14,10",@"iPad14,11",
            @"iPad15,3",@"iPad15,4",@"iPad15,5",@"iPad15,6",
            @"iPad16,8",@"iPad16,9",@"iPad16,10",@"iPad16,11"
        ]];
    });
    return [proMotion containsObject:model]?PanelProMotion:[standard containsObject:model]?Panel60:PanelUnknown;
}
static inline PanelSupport connectedPanel(NSArray *devices) {
    @try {
        if(devices.count==1)return panelForModel([devices.firstObject valueForKey:@"model"]);
    }@catch(id error){}
    return PanelUnknown;
}
static inline NSString *panelNote(PanelSupport support){
    if(support==Panel60)return L(@"iPad 屏幕最高 60 Hz",@"iPad display limited to 60 Hz");
    if(support==PanelProMotion)return L(@"iPad 支持 ProMotion",@"iPad supports ProMotion");
    return L(@"未确认 iPad 刷新率",@"iPad refresh rate unknown");
}
static inline NSString *panelDetail(PanelSupport support){
    if(support==Panel60)return L(@"这台 iPad 的屏幕最高为 60 Hz。开启虚拟屏也无法突破上限，仍可使用单屏模式。",
        @"This iPad can display up to 60 Hz even with a 120 Hz virtual display. You can still use iPad-only mode.");
    if(support==PanelProMotion)return L(@"这台 iPad 支持 ProMotion。实际显示帧率可通过 USB 检测。",
        @"This iPad supports ProMotion. Test the displayed frame rate over USB.");
    return L(@"无法确认机型。请在 iPad 技术规格中查看是否支持 ProMotion。120 Hz 仅指虚拟屏。",
        @"Check the iPad specifications for ProMotion support. 120 Hz refers to the virtual display.");
}
