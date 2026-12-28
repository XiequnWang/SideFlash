// Run the production owner/control protocol against an inert mirror process.
// No display is created or reconfigured and no Sidecar request is made.
#define main originalDriver
#include "Source/Driver.m"
#undef main
#include <assert.h>

static void expectLine(FILE *events,const char *value){
    char line[80];
    assert(fgets(line,sizeof(line),events)&&!strcmp(line,value));
}
int main(int argc,const char **argv){@autoreleasepool{
    alarm(12);
    if(argc==12&&!strcmp(argv[1],"mirror")){
        assert(atoi(argv[5])==-1314&&atoi(argv[6])==378&&atoi(argv[10])==1314&&atoi(argv[11])==985);
        printf("READY %s\n",argv[3]);fflush(stdout);
        char action=0;
        while(read(STDIN_FILENO,&action,1)==1){
            assert(action=='K');puts("KEPT");fflush(stdout);
        }
        return 0;
    }
    if(argc==2&&!strcmp(argv[1],"owner")){
        primary=CGMainDisplayID();source=123456789;pad=123456790;
        return holdMirror(CGRectMake(-1314,378,1314,985),argv[0]);
    }
    if(!unlockedConsole()){puts("SKIP handoff pipe test while locked");return 0;}
    NSTask *owner=[NSTask new];
    owner.executableURL=[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[0]]];
    owner.arguments=@[@"owner"];
    NSPipe *control=NSPipe.pipe,*output=NSPipe.pipe;
    owner.standardInput=control;owner.standardOutput=output;
    assert([owner launchAndReturnError:NULL]);
    FILE *stream=fdopen(dup(output.fileHandleForReading.fileDescriptor),"r");
    assert(stream);
    expectLine(stream,"READY 123456790\n");
    [control.fileHandleForWriting writeData:[@"K" dataUsingEncoding:NSASCIIStringEncoding]];
    expectLine(stream,"KEPT\n");
    for(int i=0;i<2;i++){
        [control.fileHandleForWriting writeData:[@"H" dataUsingEncoding:NSASCIIStringEncoding]];
        expectLine(stream,"LOST\n");
        ScreenID replacement=i?123456790:123456791;
        unsigned char packet[5]={'R'};memcpy(packet+1,&replacement,sizeof(replacement));
        [control.fileHandleForWriting writeData:[NSData dataWithBytes:packet length:5]];
        expectLine(stream,i?"READY 123456790\n":"READY 123456791\n");
    }
    [control.fileHandleForWriting closeFile];
    [owner waitUntilExit];fclose(stream);
    assert(owner.terminationStatus==0);
    puts("PASS primary confirmation forwarding, AppKit loss signal, repeated replacement iPad IDs, owner remains alive, pipe close releases child");
    return 0;
}}
