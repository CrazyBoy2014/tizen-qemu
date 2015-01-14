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
    @public void (*func)();
}
- (void)run;
@end

@implementation Runner
- (void)run;
{
    self->func();
}
@end

void ns_run_in_event_loop(void (*func)())
{
    Runner *runner = [[Runner alloc] init];
    runner->func = func;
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
