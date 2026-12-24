#pragma once
#import <Foundation/Foundation.h>
#include <mach/mach_time.h>
#include <math.h>
// AVConference reports aggregate 5 s windows. Per-tile Tx_fps and the
// configured refresh rate do not measure complete video frames.
typedef struct {
    double stamp,rate,frames,bitrate,rtt;
    unsigned long long source;
} MediaReport;
typedef struct {
    MediaReport video[12],path[24];
    int videos,paths;
    BOOL ambiguous;
} MediaSample;
typedef struct { double encoded,seconds,rtt; int rttCount; } LinkResult;
static inline double mediaValue(const char *line,const char *key){
    const char *p=strstr(line,key);
    if(!p)return -1;
    p+=strlen(key);
    char *end=NULL;
    double n=strtod(p,&end);
    return isfinite(n)&&end!=p&&n>=0?n:-1;
}
static inline void addMediaReport(MediaSample *s, const char *line,double stamp){
    if(!line||!isfinite(stamp)||stamp<=0)return;
    const char *video=strstr(line,"Health: VideoTransmitter (");
    const char *path=strstr(line,"Health: VCRC (");
    MediaReport r={.stamp=stamp,.bitrate=mediaValue(line," targetBitrate=")};
    if(r.bitrate<=0)return;
    if(video){
        // macOS may redact the transmitter address as 0x0. Treat it as
        // anonymous and require a unique active video path for each window.
        int used=0;
        if(sscanf(video,"Health: VideoTransmitter (%llx)%n",&r.source,&used)!=1||!used)return;
        if(s->videos>=12||mediaValue(line," streamID=")!=0||
           (s->videos&&s->video[0].source!=r.source)){s->ambiguous=YES;return;}
        r.rate=mediaValue(line," encodedFullFrameRate=");
        r.frames=mediaValue(line," bufferedFrameCount=");
        double full=mediaValue(line," encodedFullFrameCount=");
        if(r.frames<=0||r.frames>800||r.rate<0||r.rate>150||full<0||full>r.frames+3||fabs(r.rate*5-full)>3)return;
        if(s->videos&&fabs(stamp-s->video[s->videos-1].stamp)<.15){
            if(!r.source)s->ambiguous=YES;
            return;
        }
        s->video[s->videos++]=r;
    }else if(path){
        if(s->paths>=24||mediaValue(line," mode=")!=8||mediaValue(line," actualBitrate=")<=0)return;
        const char *ms=strstr(path," RTT=");
        int value=-1,used=0;
        if(!ms||sscanf(ms," RTT=%d ms%n",&value,&used)!=1||!used||value<0||value>3000)return;
        r.rtt=value;
        s->path[s->paths++]=r;
    }
}
static inline LinkResult summarizeMedia(const MediaSample *s,double sourceHz){
    LinkResult out={0};
    if(s->ambiguous||s->videos<3||sourceHz<1||sourceHz>150)return out;
    double sorted[12]={0},sum=0;
    // Skip the first partial window. Exclude gaps, renegotiations and
    // streams whose input cadence does not match the selected screen.
    for(int i=1;i<s->videos;i++){
        MediaReport frame=s->video[i];
        double dt=frame.stamp-s->video[i-1].stamp;
        if(dt<4.55||dt>5.45||fabs(frame.frames/dt-sourceHz)>MAX(6.,.16*sourceHz))return (LinkResult){0};
        out.seconds+=dt;sum+=frame.rate;
        int matches=0;double value=0;
        for(int j=0;j<s->paths;j++){
            MediaReport path=s->path[j];
            if(fabs(frame.stamp-path.stamp)<.10&&fabs(frame.bitrate/1000.-path.bitrate)<1.1){
                value=path.rtt;matches++;
            }
        }
        if(!frame.source&&matches!=1)return (LinkResult){0};
        if(matches==1){
            int j=out.rttCount++;
            while(j>0&&sorted[j-1]>value){sorted[j]=sorted[j-1];j--;}
            sorted[j]=value;
        }
    }
    out.encoded=sum/(s->videos-1);
    if(out.rttCount>=2)out.rtt=(sorted[(out.rttCount-1)/2]+sorted[out.rttCount/2])*.5;
    return out;
}
// Read bounded NDJSON records in memory. Return only the aggregate statistics.
static inline LinkResult readMedia(NSFileHandle *pipe,double hz){
    mach_timebase_info_data_t timebase;
    mach_timebase_info(&timebase);
    MediaSample s={0};
    char row[32768];size_t used=0;
    while(1)@autoreleasepool{
        NSData *chunk=[pipe availableData];
        if(!chunk.length)break;
        const char *bytes=chunk.bytes;
        for(NSUInteger i=0;i<chunk.length;i++){
            if(bytes[i]!='\n'){if(used<sizeof row)row[used++]=bytes[i];continue;}
            size_t n=used;used=0;
            if(!n||n==sizeof row||row[0]!='{')continue;
            id record=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:row length:n] options:0 error:nil];
            if(![record isKindOfClass:NSDictionary.class]||![record[@"subsystem"] isEqual:@"com.apple.AVConference"]||
               ![record[@"eventMessage"] isKindOfClass:NSString.class]||![record[@"machTimestamp"] isKindOfClass:NSNumber.class])continue;
            double stamp=[record[@"machTimestamp"] doubleValue]*(double)timebase.numer/timebase.denom/1e9;
            addMediaReport(&s,[record[@"eventMessage"] UTF8String],stamp);
        }
    }
    return summarizeMedia(&s,hz);
}
static inline NSTask *startMedia(NSPipe *pipe){
    NSTask *task=[NSTask new];
    task.executableURL=[NSURL fileURLWithPath:@"/usr/bin/log"];
    task.arguments=@[@"stream",@"--style",@"ndjson",@"--level",@"info",@"--predicate",
        @"process == 'avconferenced' AND subsystem == 'com.apple.AVConference' AND category == 'ViceroyTrace' AND (eventMessage CONTAINS 'Health: VideoTransmitter' OR eventMessage CONTAINS 'Health: VCRC')"];
    task.standardInput=NSFileHandle.fileHandleWithNullDevice;
    task.standardOutput=pipe;task.standardError=NSFileHandle.fileHandleWithNullDevice;
    if(![task launchAndReturnError:NULL])return nil;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,17*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if(task.running)[task terminate];
    });
    return task;
}
