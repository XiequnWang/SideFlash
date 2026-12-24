#import "DisplayName.h"
@protocol VirtualSpec <NSObject>
@property(nonatomic,copy)NSString *name;
@property(nonatomic,strong)dispatch_queue_t queue;
@property(nonatomic)unsigned int maxPixelsWide,maxPixelsHigh,serialNum,productID,vendorID;
@property(nonatomic)CGSize sizeInMillimeters;
@property(nonatomic)CGPoint whitePoint, redPrimary,greenPrimary,bluePrimary;
@end
@protocol VirtualOutput <NSObject>
-(instancetype)initWithDescriptor:(id)descriptor;
-(BOOL)applySettings:(id)configuration;
-(unsigned int)displayID;
@end
@protocol VirtualMode <NSObject>
-(instancetype)initWithWidth:(unsigned)width height:(unsigned)height refreshRate:(double)hz;
@end
static id<VirtualOutput> screen;
static ScreenID source,pad;
static ScreenID primary;
static Geometry layout;
static BOOL modeIsGood(ScreenID display){
    CGDisplayModeRef m=CGDisplayCopyDisplayMode(display);
    BOOL ok=m && fabs(CGDisplayModeGetRefreshRate(m)-120)<.5 &&
        sameGeometry(geometry(CGDisplayModeGetWidth(m),CGDisplayModeGetHeight(m),
                              CGDisplayModeGetPixelWidth(m),CGDisplayModeGetPixelHeight(m)),layout);
    if(m)CGDisplayModeRelease(m);
    return ok;
}
static BOOL makeSource(void){
    id<VirtualSpec> spec=[NSClassFromString(@"CGVirtualDisplayDescriptor") new];
    spec.queue=dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE,0);
    spec.name=screenLabel(NSLocale.preferredLanguages.firstObject,120);
    spec.maxPixelsWide=(unsigned)(layout.width*layout.scale);
    spec.maxPixelsHigh=(unsigned)(layout.height*layout.scale);
    CGSize mm=CGDisplayScreenSize(pad);
    CGFloat ratio=(CGFloat)layout.width/layout.height;
    if(mm.width<50 || mm.width>500 || mm.height<50 || mm.height>500 || fabs(mm.width/mm.height-ratio)>.035){
        mm=CGSizeMake(spec.maxPixelsWide*25.4/264.,spec.maxPixelsHigh*25.4/264.);
    }
    spec.sizeInMillimeters=mm;
    spec.vendorID=1439; spec.productID=120; spec.serialNum=0x53633132;
    spec.whitePoint=CGPointMake(.3127,.329);spec.redPrimary=CGPointMake(.64,.33);spec.greenPrimary=CGPointMake(.30,.60);spec.bluePrimary=CGPointMake(.15,.06);
    screen=[(id<VirtualOutput>)[NSClassFromString(@"CGVirtualDisplay") alloc] initWithDescriptor:spec];
    if(!screen)return NO;
    id mode=[(id<VirtualMode>)[NSClassFromString(@"CGVirtualDisplayMode") alloc] initWithWidth:(unsigned)layout.width height:(unsigned)layout.height refreshRate:120.0];
    id config=[NSClassFromString(@"CGVirtualDisplaySettings") new];
    [config setValue:@(layout.scale==2) forKey:@"hiDPI"]; [config setValue:@[mode] forKey:@"modes"];
    if(![screen applySettings:config])return NO;
    source=screen.displayID;
    for(int i=0;i<40 && !CGDisplayIsOnline(source);i++)spin(.1);
    // Let WindowServer publish the mode. The mirror helper will check it
    // again from a new process before it makes a configuration change.
    for(int i=0;i<20 && !modeIsGood(source);i++)spin(.05);
    spin(.12);
    return source && CGDisplayIsOnline(source)&&!CGDisplayIsMain(source) && CGMainDisplayID()==primary;
}
