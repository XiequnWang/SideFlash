#pragma once
// The owner alone reads the controller pipe. Keep the virtual desktop alive
// across the disappearance of the native iPad display, never past the deadline.
// Each mirror gets fresh WindowServer state and its own lifetime pipe.
static void releaseSource(void){
    if(!screen)return;
    CGDisplayFadeReservationToken reservation=kCGDisplayFadeReservationInvalidToken;
    // A bounded reservation never draws a fade or changes any display mode.
    if(primary==CGMainDisplayID()&&unlockedConsole())CGAcquireDisplayFadeReservation(1.5,&reservation);
    @try {
        screen=nil;
        for(int i=0;i<12&&source&&CGDisplayIsOnline(source);i++)spin(.035);
    }@finally{
        if(reservation)CGReleaseDisplayFadeReservation(reservation);
    }
}
static int disconnectWhileMirrored(char command){
    if(!loadSidecarManager())return 30;
    for(int i=0;i<10&&!controlledPad()&&!stopped();i++)spin(.07);
    if(stopped()||!unlockedConsole()||CGMainDisplayID()!=primary||soleDisplay())return 35;
    id device=controlledPad();
    if(!device)return 36;
    NSUserDefaults *prefs=[[NSUserDefaults alloc]initWithSuiteName:@"local.sidecar.refreshswitch"];
    NSString *key=identity(device);
    BOOL wired=command=='U';
    if(transport(device)!=(wired?2:1))return 49;
    BOOL matches=[key isEqual:[prefs stringForKey:targetKey]];
    if(!wired)matches=matches||[key isEqual:preferredWiFi(prefs)];
    if(!matches)return wired?32:49;
    if(wired?!soleUSBPad():!noUSBPad())return 35;
    return disconnectPad(device)?0:36;
}
static int holdMirror(CGRect connected,const char *exe){
    NSURL *url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:exe]];
    while(!stopped())@autoreleasepool{
        NSPipe *life=NSPipe.pipe;
        NSTask *child=[NSTask new];child.executableURL=url;
        child.arguments=@[@"mirror",@(source).stringValue,@(pad).stringValue,@(primary).stringValue,
                          @((int)connected.origin.x).stringValue,@((int)connected.origin.y).stringValue,
                          @(layout.width).stringValue,@(layout.height).stringValue,@(layout.scale).stringValue,
                          @((int)connected.size.width).stringValue,@((int)connected.size.height).stringValue];
        child.standardInput=life;child.standardOutput=NSFileHandle.fileHandleWithStandardOutput;
        if(![child launchAndReturnError:NULL])return 16;
        struct pollfd input={STDIN_FILENO,POLLIN,0};
        int status=0;
        BOOL closing=NO, handoff=NO;
        @try {
            while(child.running)@autoreleasepool{
                int n=poll(&input,1,220);
                if(n<0&&errno==EINTR)continue;
                if(!n&&!exitRequested&&getppid()!=1){spin(.005);continue;}
                char command=0;
                if(n>0&&(input.revents&POLLIN)&&read(STDIN_FILENO,&command,1)==1){
                    if(command=='K'){
                        // Forward the user's confirmation to the original mirror helper.
                        if(![life.fileHandleForWriting writeData:[NSData dataWithBytes:&command length:1] error:nil]){status=38;break;}
                        continue;
                    }
                    if(command=='H'){handoff=YES;break;}
                    if(command=='U'||command=='W')status=disconnectWhileMirrored(command);
                }
                closing=YES;
                // Drop our source while the mirror is still intact. On normal
                // exit macOS can restore native Sidecar in one reconfiguration.
                releaseSource();
                break;
            }
        }@finally{
            [life.fileHandleForWriting closeFile];[child waitUntilExit];
        }
        if(closing)return status;
        if(!handoff&&child.terminationStatus!=15)return child.terminationStatus;
        if(exitRequested||getppid()==1||CGMainDisplayID()!=primary||!unlockedConsole())return 15;
        puts("LOST");fflush(stdout);
        double deadline=NSProcessInfo.processInfo.systemUptime+10;
        for(;;){
            if(exitRequested||getppid()==1||NSProcessInfo.processInfo.systemUptime>=deadline)return 15;
            int n=poll(&input,1,200);
            if(n<0&&errno==EINTR)continue;
            if(!n){spin(.005);continue;}
            char reply[5];
            if(n<0||!(input.revents&POLLIN)||read(STDIN_FILENO,reply,1)!=1)return 15;
            if(reply[0]=='H')continue; // Both observers can see the same removal.
            if(reply[0]!='R'||read(STDIN_FILENO,reply+1,4)!=4)return 15;
            memcpy(&pad,reply+1,sizeof(pad));
            if(!pad||pad==primary||pad==source||CGMainDisplayID()!=primary||!unlockedConsole())return 15;
            break;
        }
    }
    return 0;
}
