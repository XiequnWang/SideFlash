#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Read both the desktop size and the backing size. Preserving both avoids
// changing the user's scaling or trying to match a model by name.
typedef struct {size_t width,height,scale;} Geometry;
static inline Geometry geometry(size_t w,size_t h,size_t px,size_t py){
    if(w<320 || h<320 || w>4096 || h>4096 || px>6144 || py>6144)return (Geometry){0};
    for(size_t factor=1;factor<=2;factor++){
        if(w*factor==px && h*factor==py)return (Geometry){w,h,factor};
    }
    return (Geometry){0};
}
static inline bool sameGeometry(Geometry a,Geometry b){
    return a.scale && a.width==b.width && a.height==b.height && a.scale==b.scale;
}
