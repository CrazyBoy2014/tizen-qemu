#import <Cocoa/Cocoa.h>
#import "ns_event.h"

// ns event loop for receive the events from cocoa framework
void ns_event_loop(int* keepRunning)
{
    NSDate* distantFuture;

    NSRunLoop* theRunLoop = [NSRunLoop currentRunLoop];
    do {
         distantFuture = [NSDate dateWithTimeIntervalSinceNow:0.5];
    }
    while (*keepRunning && [theRunLoop runMode:NSDefaultRunLoopMode beforeDate:distantFuture]);
    // return [[NSRunLoop currentRunLoop] runUntilDate: [NSDate dateWithTimeIntervalSinceNow: 1]];
}

@interface Runner : NSObject
{
    @public void (*func_void)();
    @public void (*func_int)(int iArg);
    @public int iArg;
}
- (void)run;
@end

@implementation Runner
- (void)run;
{
    if (self->func_void) {
        self->func_void();
    }
    if (self->func_int) {

        self->func_int(self->iArg);
    }
}
@end

void ns_run_in_event_loop(void (*func)())
{
    Runner *runner = [[Runner alloc] init];
    runner->func_void = func;
    [runner performSelectorOnMainThread:@selector(run) withObject:nil waitUntilDone:YES];
    [runner release];
}

void ns_run_in_event_loop_with_int(void (*func)(int iArg), int iArg)
{
    Runner *runner = [[Runner alloc] init];
    runner->func_int = func;
    runner->iArg = iArg;
    [runner performSelectorOnMainThread:@selector(run) withObject:nil waitUntilDone:YES];
    [runner release];
}

void set_application_icon(char *path)
{
    NSString *iconPath = [[NSString alloc] initWithUTF8String:path];
    NSImage *iconImage = [[NSImage alloc] initWithContentsOfFile:iconPath];
    [[NSApplication sharedApplication] setApplicationIconImage:iconImage];

    [iconImage release];
    [iconPath release];
}
