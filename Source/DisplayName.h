#pragma once
#import <Foundation/Foundation.h>
// System Settings and Finder follow macOS. The separate in-app language
// override affects the menu and the preferences window only.
static inline NSString *screenLabel(NSString *language,unsigned product) {
    BOOL zh=[language.lowercaseString hasPrefix:@"zh"];
    if(product==602)return zh?@"SideFlash · 主屏":@"SideFlash · Primary";
    return @"SideFlash · 120 Hz";
}
