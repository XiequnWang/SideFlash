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
