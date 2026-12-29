#pragma once
#import <AppKit/AppKit.h>

// Fixed-size template. Only a verified mirror earns the speed chevrons.
// The auto-connect preference is independent of what's on screen.
typedef NS_ENUM(NSInteger, StatusGlyph) { GlyphStandard, GlyphOff, GlyphBusy, GlyphError, GlyphNative, GlyphLocked, GlyphCount };
enum { StatusFrameCount=18 };
static const double statusFrameDuration=.060;
static void roundedInk(CGContextRef c, CGFloat x, CGFloat y, CGFloat w, CGFloat h, CGFloat r) {
    CGPathRef path = CGPathCreateWithRoundedRect(CGRectMake(x,y,w,h),r,r,NULL);
    CGContextAddPath(c,path);
    CGContextFillPath(c);
    CGPathRelease(path);
}
// The frame after the last animation frame is the still ellipsis used
// for Reduce Motion. All frames share the exact same iPad silhouette.
static NSImage *statusImage(StatusGlyph glyph,NSUInteger frame) {
    static NSImage *icons[GlyphCount+StatusFrameCount];
    NSUInteger slot=glyph==GlyphBusy&&frame<StatusFrameCount?GlyphCount+frame:glyph;
    if(icons[slot])return icons[slot];
    NSImage *icon = [NSImage imageWithSize:NSMakeSize(20,18) flipped:NO drawingHandler:^BOOL(NSRect dst){
        CGContextRef c = NSGraphicsContext.currentContext.CGContext;
        CGContextSaveGState(c);
        CGContextSetGrayFillColor(c,0,1);
        CGContextSetGrayStrokeColor(c,0,1);
        CGContextSetLineJoin(c,kCGLineJoinRound);
        CGContextSetLineCap(c,kCGLineCapRound);
        roundedInk(c,0,1.5,20,15,3.15);
        CGContextSetBlendMode(c,kCGBlendModeClear);
        roundedInk(c,1.5,3,17,12,1.7);
        CGContextSetBlendMode(c,kCGBlendModeNormal);
        roundedInk(c,6.75,4,6.5,1.15,.575);
        if(glyph==GlyphOff){
            // Two broken link halves with open ends facing the center.
            CGContextTranslateCTM(c,10,9.9);
            for(int i=0;i<2;i++){
                CGContextSetLineWidth(c,1.55);
                CGContextMoveToPoint(c,-2,2);
                CGContextAddLineToPoint(c,-4.1,2);
                CGContextAddArc(c,-4.1,0,2,M_PI_2,3*M_PI_2,0);
                CGContextAddLineToPoint(c,-2,-2);
                CGContextStrokePath(c);
                CGContextSetLineWidth(c,1.25);
                CGContextMoveToPoint(c,-.55,3.2);
                CGContextAddLineToPoint(c,.15,1.8);
                CGContextStrokePath(c);
                CGContextRotateCTM(c,M_PI);
            }
        }else if(glyph==GlyphStandard||glyph==GlyphNative){
            CGContextSetLineWidth(c,1.85);
            for(int i=0;i<(glyph==GlyphNative?1:2);i++){
                CGFloat x=glyph==GlyphNative?8.5:6+i*5;
                CGContextMoveToPoint(c,x,12.65);
                CGContextAddLineToPoint(c,x+3,10);
                CGContextAddLineToPoint(c,x,7.35);
            }
            CGContextStrokePath(c);
        }else if(glyph==GlyphLocked){
            CGContextSetLineWidth(c,1.35);
            CGContextMoveToPoint(c,7.95,10);
            CGContextAddLineToPoint(c,7.95,11.5);
            CGContextAddArc(c,10,11.5,2.05,M_PI,0,1);
            CGContextAddLineToPoint(c,12.05,10);
            CGContextStrokePath(c);
            roundedInk(c,6.25,6.25,7.5,4.6,1.05);
        }else if(glyph==GlyphBusy){
            for(int i=0;i<3;i++){
                CGFloat pulse=0;
                if(frame<StatusFrameCount){
                    double wave=.5+.5*cos(2*M_PI*((double)frame/StatusFrameCount-i*.225));
                    pulse=wave*wave*wave;
                    CGContextSetAlpha(c,.42+.58*pulse);
                }
                CGFloat r=1.1+.34*pulse;
                CGContextFillEllipseInRect(c,CGRectMake(5.5+4.5*i-r,9.7+.95*pulse-r,2*r,2*r));
            }
        }else if(glyph==GlyphError){
            roundedInk(c,9,9.55,2,3.95,.9);
            CGContextFillEllipseInRect(c,CGRectMake(9,6.5,2,2));
        }
        CGContextRestoreGState(c);
        return YES;
    }];
    icon.template=YES;
    icons[slot]=icon;
    return icon;
}
static NSImage *statusIcon(StatusGlyph glyph) {
    return statusImage(glyph,StatusFrameCount);
}
