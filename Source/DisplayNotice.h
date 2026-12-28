#pragma once
// A mode is restored as a whole, but a notice should name the specific change.
typedef NS_OPTIONS(NSUInteger, DisplayFields) {
    FieldResolution=1, FieldScaling=2, FieldRefresh=4, FieldHDR=8, FieldProfile=16
};
static inline DisplayFields displayFields(MainDisplayState *before,MainDisplayState *now){
    DisplayFix changes=[now changesFrom:before];
    DisplayFields fields=0;
    if((changes&FixMode)&&before.mode.count==5&&now.mode.count==5){
        NSArray *a=before.mode,*b=now.mode;
        if(![a[2] isEqual:b[2]]||![a[3] isEqual:b[3]])fields|=FieldResolution;
        if(![a[0] isEqual:b[0]]||![a[1] isEqual:b[1]])fields|=FieldScaling;
        // A zero rate provides no fixed Hz reading for a user to check.
        if([a[4] doubleValue]>0&&[b[4] doubleValue]>0&&![a[4] isEqual:b[4]])fields|=FieldRefresh;
    }
    if(changes&FixHDR)fields|=FieldHDR;
    if(changes&FixProfile)fields|=FieldProfile;
    return fields;
}
static inline NSString *displayNotice(DisplayFields fields){
    NSMutableArray *names=[NSMutableArray array];
    if(fields&FieldResolution)[names addObject:L(@"分辨率",@"resolution")];
    if(fields&FieldScaling)[names addObject:L(@"缩放",@"scaling")];
    if(fields&FieldRefresh)[names addObject:L(@"刷新率",@"refresh rate")];
    if(fields&FieldHDR)[names addObject:@"HDR"];
    if(fields&FieldProfile)[names addObject:L(@"色彩描述文件",@"color profile")];
    return [NSString stringWithFormat:L(@"请在「系统设置 → 显示器」中检查主屏的%@。",
        @"Check %@ in System Settings → Displays."),[names componentsJoinedByString:L(@"、",@", ")]];
}
