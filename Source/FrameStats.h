#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef struct {
    double last, seconds;
    int intervals, enqueued, displayed;
} FrameStats;

// The first event may describe the previous, idle screen. Measure only
// complete intervals between two events on the same monotonic clock.
static inline bool addCounters(FrameStats *s,const char *line,double now){
    if(!strstr(line,"avconferenced"))return false;
    const char *p=strstr(line,"recent frames: enqueued:");
    int input=0, output=0;
    if(!p || sscanf(p,"recent frames: enqueued: %8d, displayed: %8d",&input,&output)!=2)return false;
    if(!isfinite(now) || input<1 || output<1 || output>input || input>5000)return false;
    double delta=now-s->last;
    if(!s->last){s->last=now; return false;}
    if(delta<.75)return false;
    s->last=now;
    if(delta>10 || input/delta>150 || input/delta<1){*s=(FrameStats){.last=now};return false;}
    s->seconds+=delta;
    s->enqueued+=input;
    s->displayed+=output;
    s->intervals++;
    return s->intervals>=2 && s->seconds>=9;
}
