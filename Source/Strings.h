#pragma once
#import <AppKit/AppKit.h>
static BOOL showEnglish;
static inline NSString *L(NSString *zh,NSString *en){return showEnglish?en:zh;}
