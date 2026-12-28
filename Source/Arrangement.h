#pragma once
#import <CoreGraphics/CoreGraphics.h>

// Accept only edge-to-edge layouts with a usable cursor crossing. Never
// restore a remembered location across a gap or over another display.
static inline bool sharesDisplayEdge(CGRect a,CGRect b){
    if(CGRectIsEmpty(a)||CGRectIsEmpty(b)||CGRectIntersectsRect(a,b))return false;
    double horizontal=fmin(CGRectGetMaxX(a),CGRectGetMaxX(b))-fmax(CGRectGetMinX(a),CGRectGetMinX(b));
    double vertical=fmin(CGRectGetMaxY(a),CGRectGetMaxY(b))-fmax(CGRectGetMinY(a),CGRectGetMinY(b));
    return (horizontal==0 && vertical>=48) || (vertical==0 && horizontal>=48);
}

// Preserve the edge and offset, not the old upper-left corner. Changing
// width on the left or height above otherwise leaves a gap or an overlap.
static inline bool projectOrigin(CGRect desk,CGRect from,CGSize size,CGPoint *out){
    if(!out || !isfinite(size.width)||!isfinite(size.height)||
       !isfinite(from.origin.x)||!isfinite(from.origin.y)||
       !sharesDisplayEdge(desk,from))return false;
    CGRect to={from.origin,size};
    if(CGRectGetMaxX(from)==CGRectGetMinX(desk))to.origin.x=CGRectGetMinX(desk)-size.width;
    if(CGRectGetMaxY(from)==CGRectGetMinY(desk))to.origin.y=CGRectGetMinY(desk)-size.height;
    if(!sharesDisplayEdge(desk,to))return false;
    *out=to.origin;return true;
}
