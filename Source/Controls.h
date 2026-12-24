#pragma once
#import <ServiceManagement/ServiceManagement.h>
#import <Carbon/Carbon.h>
#import "Motion.h"
#import "Strings.h"

// All UI is native AppKit. No input tap or Accessibility permission is used.
static OSStatus showPanelKey(EventHandlerCallRef handler,EventRef event,void *context){
    EventHotKeyID key={0};
    if(GetEventParameter(event,kEventParamDirectObject,typeEventHotKeyID,NULL,sizeof(key),NULL,&key)!=noErr ||
       key.signature!='SFRH' || key.id!=1)return eventNotHandledErr;
    id target=(__bridge id)context;
    dispatch_async(dispatch_get_main_queue(),^{
        [NSApp sendAction:NSSelectorFromString(@"showTools:") to:target from:nil];
    });
    return noErr;
}
static inline NSString *geometryText(void){
    ScreenID d=motionDisplay();
    Geometry g=readGeometry(d);
    if(!g.scale)return @"";
    CGDisplayModeRef m=CGDisplayCopyDisplayMode(d);
    if(!m)return @"";
    double hz=CGDisplayModeGetRefreshRate(m);
    CGDisplayModeRelease(m);
    NSString *suffix=hz>0?[NSString stringWithFormat:@"  ·  %.0f Hz",hz]:@"";
    return [NSString stringWithFormat:@"%zu × %zu%@%@",g.width,g.height,g.scale==2?@"  HiDPI":@"",suffix];
}
static NSTextField *labelIn(NSView *view,NSRect frame,NSString *title,CGFloat size,NSFontWeight weight,NSColor *color){
    NSTextField *label=[NSTextField labelWithString:title];
    label.font=[NSFont systemFontOfSize:size weight:weight];
    label.textColor=color;
    label.lineBreakMode=NSLineBreakByTruncatingTail;
    label.frame=frame;[view addSubview:label];
    return label;
}
static NSSwitch *switchIn(NSView *view,CGFloat y,NSString *title,id owner,SEL action){
    NSSwitch *toggle=[NSSwitch new];
    toggle.target=owner;toggle.action=action;
    [toggle sizeToFit];
    [toggle setFrameOrigin:NSMakePoint(NSWidth(view.bounds)-24-toggle.frame.size.width,y)];
    [toggle setAccessibilityLabel:title];[view addSubview:toggle];
    return toggle;
}
static void divider(NSView *view,CGFloat y){
    NSBox *line=[[NSBox alloc] initWithFrame:NSMakeRect(24,y,NSWidth(view.bounds)-48,1)];
    line.boxType=NSBoxSeparator;[view addSubview:line];
}
