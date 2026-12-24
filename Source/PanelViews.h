#pragma once
#import "Link.h"
#import "Artwork.h"
static NSView *surface(NSView *parent,NSRect frame){
    NSBox *box=[[NSBox alloc]initWithFrame:frame];
    box.boxType=NSBoxCustom;box.titlePosition=NSNoTitle;box.contentViewMargins=NSZeroSize;
    box.cornerRadius=16;box.fillColor=NSColor.controlBackgroundColor;
    box.borderWidth=1;box.borderColor=[NSColor.separatorColor colorWithAlphaComponent:.22];
    [parent addSubview:box];return box.contentView;
}
static NSTextField *paragraph(NSView *parent,NSRect frame,NSString *value){
    NSTextField *t=labelIn(parent,frame,value,12.5,NSFontWeightRegular,NSColor.secondaryLabelColor);
    t.maximumNumberOfLines=0;t.lineBreakMode=NSLineBreakByWordWrapping;
    t.cell.wraps=YES;t.cell.usesSingleLineMode=NO;
    return t;
}
static NSButton *actionButton(NSView *view,NSRect frame,NSString *title,id target,SEL action){
    NSButton *b=[NSButton buttonWithTitle:title target:target action:action];
    b.bezelStyle=NSBezelStylePush;b.frame=frame;
    [view addSubview:b];return b;
}
static void addSymbol(NSView *parent,CGFloat x,CGFloat y,NSString *name,NSColor *tint){
    NSImage *symbol=[NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    if(!symbol)return;
    NSImageView *iv=[NSImageView imageViewWithImage:symbol];
    iv.symbolConfiguration=[NSImageSymbolConfiguration configurationWithPointSize:17 weight:NSFontWeightMedium];
    iv.contentTintColor=tint;iv.frame=NSMakeRect(x,y,27,25);[parent addSubview:iv];
}
static void tip(NSView *v,CGFloat y,NSString *symbol,NSString *title,NSString *detail){
    addSymbol(v,20,y-2,symbol,NSColor.controlAccentColor);
    labelIn(v,NSMakeRect(60,y,407,21),title,14,NSFontWeightSemibold,NSColor.labelColor);
    paragraph(v,NSMakeRect(60,y-55,405,55),detail);
}
static NSImage *guideArt(void){
    return [NSImage imageWithSize:NSMakeSize(480,92) flipped:NO drawingHandler:^BOOL(NSRect rect){
        NSBezierPath *base=[NSBezierPath bezierPathWithRoundedRect:rect xRadius:17 yRadius:17];
        NSGradient *grad=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithSRGBRed:.06 green:.15 blue:.37 alpha:1]
                                                     endingColor:[NSColor colorWithSRGBRed:.09 green:.42 blue:.76 alpha:1]];
        [grad drawInBezierPath:base angle:16];
        [[NSColor colorWithWhite:1 alpha:.08] setStroke];
        for(int i=1;i<=3;i++){
            CGFloat radius=35+24*i;
            [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(393-radius,46-radius,2*radius,2*radius)] stroke];
        }
        [NSGraphicsContext saveGraphicsState];
        NSAffineTransform *t=NSAffineTransform.transform;
        [t translateXBy:327 yBy:-15];[t scaleBy:.122];[t concat];flashDevices();
        [NSGraphicsContext restoreGraphicsState];
        return YES;
    }];
}
