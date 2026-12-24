#pragma once
#import <AppKit/AppKit.h>
// Shared vector artwork for the application and the Quick Start banner.
static NSColor *flashInk(unsigned hex){
    return [NSColor colorWithSRGBRed:(hex>>16)/255. green:((hex>>8)&255)/255. blue:(hex&255)/255. alpha:1];
}
static NSBezierPath *flashRect(double x,double y,double w,double h,double radius){
    return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,w,h) xRadius:radius yRadius:radius];
}
static void flashFill(NSBezierPath *p,NSArray *colors,CGFloat angle){
    [[[NSGradient alloc]initWithColors:colors] drawInBezierPath:p angle:angle];
}
static void flashShade(NSBezierPath *p,CGFloat radius,CGFloat dy,CGFloat opacity){
    [NSGraphicsContext saveGraphicsState];
    NSShadow *shadow=NSShadow.new;
    shadow.shadowOffset=NSMakeSize(0,dy);shadow.shadowBlurRadius=radius;
    shadow.shadowColor=[flashInk(0x030c30) colorWithAlphaComponent:opacity];[shadow set];
    [flashInk(0x14265d) setFill];[p fill];
    [NSGraphicsContext restoreGraphicsState];
}
static void flashDisplay(NSBezierPath *glass,BOOL pad){
    [NSGraphicsContext saveGraphicsState];
    [glass addClip];
    NSRect bounds=glass.bounds;
    NSAffineTransform *t=NSAffineTransform.transform;
    [t translateXBy:bounds.origin.x yBy:bounds.origin.y];
    [t scaleXBy:bounds.size.width/500. yBy:bounds.size.height/360.];[t concat];
    NSBezierPath *base=flashRect(-2,-2,504,364,0);
    flashFill(base,pad?@[flashInk(0x39139d),flashInk(0x7342ef),flashInk(0x49bbff)]:
                        @[flashInk(0x193ad2),flashInk(0x079efe),flashInk(0x5effef)],60);
    // One broad curved sweep, with an offset highlight on the nearer screen.
    NSBezierPath *arc=NSBezierPath.bezierPath;
    [arc moveToPoint:NSMakePoint(-5,-10)];
    [arc lineToPoint:NSMakePoint(-5,pad?60:104)];
    [arc curveToPoint:NSMakePoint(507,pad?356:395) controlPoint1:NSMakePoint(170,pad?94:267) controlPoint2:NSMakePoint(354,pad?148:130)];
    [arc lineToPoint:NSMakePoint(507,-10)];[arc closePath];
    flashFill(arc,pad?@[flashInk(0x5444fc),flashInk(0x63dcff),flashInk(0xf4ffff)]:
                       @[flashInk(0x1c177b),flashInk(0x1855ed),flashInk(0x35d7ff)],140);
    if(pad){
        NSBezierPath *lower=NSBezierPath.bezierPath;
        [lower moveToPoint:NSMakePoint(-8,-5)];[lower lineToPoint:NSMakePoint(-8,8)];
        [lower curveToPoint:NSMakePoint(510,358) controlPoint1:NSMakePoint(238,54) controlPoint2:NSMakePoint(412,168)];
        [lower lineToPoint:NSMakePoint(510,-5)];[lower closePath];
        flashFill(lower,@[flashInk(0x15198c),flashInk(0x214dff),flashInk(0x1ad3fc)],50);
        [NSColor.whiteColor setFill];[flashRect(182,16,136,11,5.5) fill];
    }
    [NSGraphicsContext restoreGraphicsState];
}
static void flashDevices(void){
    NSBezierPath *foot=flashRect(254,273,300,31,15);
    flashShade(foot,14,-10,.45);
    flashFill(flashRect(359,288,95,134,12),@[flashInk(0xe5f3ff),flashInk(0x8299cc),flashInk(0x40518a)],90);
    flashFill(foot,@[flashInk(0x98b8f3),flashInk(0xfafcff),flashInk(0xb3cafa)],90);
    NSBezierPath *monitor=flashRect(157,365,579,420,52);
    flashShade(monitor,35,-15,.52);
    flashFill(monitor,@[flashInk(0xb0ccf9),flashInk(0xefedff),flashInk(0xffffff)],66);
    flashDisplay(flashRect(187,395,519,360,25),NO);
    NSBezierPath *pad=flashRect(397,212,474,375,64);
    flashShade(pad,42,-12,.68);
    flashFill(pad,@[flashInk(0xabc4ff),flashInk(0xffffff),flashInk(0xd4e4ff),flashInk(0xffffff)],58);
    flashDisplay(flashRect(425,240,418,319,39),YES);
}
