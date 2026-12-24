#import "Source/LinkMetrics.h"
#include <assert.h>
static const char *tx="Health: VideoTransmitter (0xabcd) streamID=0, bufferedFrameCount=600, encodedFullFrameCount=550, encodedFullFrameRate=110.0, targetBitrate=37517000";
static const char *rx="Health: VCRC (0x1234) mode=8, targetBitrate=37517 kbps, actualBitrate=1200 kbps, RTT=5 ms,";
int main(void){@autoreleasepool{
    MediaSample s={0};
    addMediaReport(&s,"Health: VideoTransmitter (0xabcd) streamID=0, bufferedFrameCount=600, encodedFullFrameCount=1, encodedFullFrameRate=0.2, targetBitrate=37517000",100);
    addMediaReport(&s,rx,100);
    addMediaReport(&s,tx,105);
    addMediaReport(&s,tx,105.001);
    addMediaReport(&s,rx,105.02);
    assert(!summarizeMedia(&s,120).seconds);
    addMediaReport(&s,tx,110);
    addMediaReport(&s,"Health: VCRC (0x1234) mode=8, targetBitrate=37517 kbps, actualBitrate=3200 kbps, RTT=7 ms,",110.01);
    LinkResult r=summarizeMedia(&s,120);
    assert(r.seconds==10&&r.rttCount==2&&r.rtt==6&&r.encoded==110);
    assert(!summarizeMedia(&s,60).seconds);
    addMediaReport(&s,tx,115);
    addMediaReport(&s,rx,115.03);
    assert(summarizeMedia(&s,120).rtt==5);
    addMediaReport(&s,rx,115.02);
    assert(summarizeMedia(&s,120).rttCount==2);
    addMediaReport(&s,"Health: VCRC (0x1234) mode=8, targetBitrate=37517 kbps, actualBitrate=1200 kbps, RTT=5 s,",110.02);
    addMediaReport(&s,"Health: VCRC (0x1234) mode=8, targetBitrate=25000 kbps, actualBitrate=1200 kbps, RTT=9 ms,",110.02);
    assert(summarizeMedia(&s,120).rttCount==2);
    MediaSample gap=s;addMediaReport(&gap,tx,125);
    assert(!summarizeMedia(&gap,120).seconds);
    addMediaReport(&s,"Health: VideoTransmitter (0xbcde) streamID=0, targetBitrate=1000000",115);
    assert(!summarizeMedia(&s,120).seconds);
    MediaSample hidden={0};
    for(int i=0;i<3;i++){
        addMediaReport(&hidden,"Health: VideoTransmitter (0x0) streamID=0, bufferedFrameCount=599, encodedFullFrameCount=599, encodedFullFrameRate=119.800003, targetBitrate=37517000",100+i*5);
        addMediaReport(&hidden,rx,100+i*5);
    }
    assert(fabs(summarizeMedia(&hidden,120).encoded-119.8)<.001);
    addMediaReport(&hidden,rx,110.03);
    assert(!summarizeMedia(&hidden,120).seconds);
    puts("PASS complete frames, partial windows, duplicate reports, cadence, time gaps, ambiguous streams, RTT matching and median");
    return 0;
}}
