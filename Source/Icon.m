#import "Artwork.h"
static void paint(void){
    NSBezierPath *tile=flashRect(92,92,840,840,190);
    flashShade(tile,20,-16,.2);
    flashFill(tile,@[flashInk(0x090e33),flashInk(0x102775),flashInk(0x2677f4)],62);
    [NSGraphicsContext saveGraphicsState];[tile addClip];
    [[NSColor.whiteColor colorWithAlphaComponent:.26] setStroke];
    tile.lineWidth=7;[tile stroke];
    [NSGraphicsContext restoreGraphicsState];
    flashDevices();
}
int main(void){@autoreleasepool{
    for(int w=16;w<=512;w*=2){ if(w==64)continue;for(int scale=1;scale<=2;scale++){
        int n=w*scale;
        NSBitmapImageRep *b=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:n pixelsHigh:n bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
        NSGraphicsContext *ctx=[NSGraphicsContext graphicsContextWithBitmapImageRep:b];[NSGraphicsContext saveGraphicsState];
        NSGraphicsContext.currentContext=ctx;
        CGContextScaleCTM(ctx.CGContext,n/1024.,n/1024.);paint();
        [NSGraphicsContext restoreGraphicsState];
        NSString *p=[NSString stringWithFormat:@"Pad.iconset/icon_%dx%d%@.png",w,w,scale==2?@"@2x":@""];
        if(![[b representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:p atomically:YES])return 1;
    }} return 0;
}}
