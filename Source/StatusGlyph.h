#pragma once
#import <AppKit/AppKit.h>

// Fixed-size template. Only a verified mirror earns the speed chevrons.
// The auto-connect preference is independent of what's on screen.
typedef NS_ENUM(NSInteger, StatusGlyph) { GlyphStandard, GlyphOff, GlyphBusy, GlyphError, GlyphCount };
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
        if(glyph==GlyphStandard){
            CGContextSetLineWidth(c,1.85);
            for(int i=0;i<2;i++){
                CGFloat x=6+i*5;
                CGContextMoveToPoint(c,x,12.65);
                CGContextAddLineToPoint(c,x+3,10);
                CGContextAddLineToPoint(c,x,7.35);
            }
            CGContextStrokePath(c);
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
