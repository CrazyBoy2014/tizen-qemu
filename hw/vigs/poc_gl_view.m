#import <OpenGL/gl.h>
#import <OpenGL/glext.h>
#import <Cocoa/Cocoa.h>

#ifndef kCGLPFAOpenGLProfile
#   define kCGLPFAOpenGLProfile 99
#   define kCGLOGLPVersion_3_2_Core 0x3200
#   define kCGLOGLPVersion_Legacy 0x1000
#endif

@interface POCGLView : NSView
{
    @public NSOpenGLContext *ctx;
}

- (id) initWithFrame:(NSRect)frameRect shareContext:(NSOpenGLContext*)context gl2:(BOOL)gl2;

@end

@interface POCGLController : NSObject
{
}
@end

@implementation POCGLController
- (id) initWithView:(NSView*)view;
{
    self = [super init];

    NSWindow *wnd = [[NSWindow alloc] initWithContentRect:[view frame]
                                      styleMask:NSTitledWindowMask|NSMiniaturizableWindowMask|NSClosableWindowMask
                                      backing:NSBackingStoreBuffered defer:NO];

    [wnd setTitle:[NSString stringWithFormat:@"POCGLView"]];
    [wnd setContentView:view];
    [wnd makeKeyAndOrderFront:nil];

    return self;
}

@end

@implementation POCGLView

- (id) initWithFrame:(NSRect)frameRect shareContext:(NSOpenGLContext*)context gl2:(BOOL)gl2
{
    NSOpenGLPixelFormatAttribute attribs_gl2[] =
    {
        kCGLPFAAccelerated,
        kCGLPFADoubleBuffer,
        kCGLPFAMinimumPolicy,
        kCGLPFAColorSize, 32,
        kCGLPFAAlphaSize, 8,
        kCGLPFADepthSize, 24,
        kCGLPFAStencilSize, 8,
        kCGLPFANoRecovery,
        0
    };

    NSOpenGLPixelFormatAttribute attribs_gl3[] =
    {
        kCGLPFAAccelerated,
        kCGLPFADoubleBuffer,
        kCGLPFAMinimumPolicy,
        kCGLPFAColorSize, 32,
        kCGLPFAAlphaSize, 8,
        kCGLPFADepthSize, 24,
        kCGLPFAStencilSize, 8,
        kCGLPFANoRecovery,
        kCGLPFAOpenGLProfile, kCGLOGLPVersion_3_2_Core,
        0
    };

    NSOpenGLPixelFormat *fmt;

    if (gl2) {
        fmt = [[NSOpenGLPixelFormat alloc] initWithAttributes:attribs_gl2];
    } else {
        fmt = [[NSOpenGLPixelFormat alloc] initWithAttributes:attribs_gl3];
    }

    ctx = [[NSOpenGLContext alloc] initWithFormat:fmt shareContext:context];

    self = [super initWithFrame:frameRect];

    return self;
}

@end

CGLContextObj createPOCGLView(int x, int y, int w, int h, CGLContextObj share_context, bool gl_2);

CGLContextObj createPOCGLView(int x, int y, int w, int h, CGLContextObj share_context, bool gl_2)
{
    [NSApplication sharedApplication];

    POCGLView *view = [[POCGLView alloc] initWithFrame:NSMakeRect(x, y, w, h)
                                         shareContext:[[NSOpenGLContext alloc] initWithCGLContextObj:share_context]
                                         gl2:gl_2];

    POCGLController *c = [[POCGLController alloc] initWithView:view];
    [NSApp setDelegate:c];

    [view->ctx setView:view];

    NSDate *now = [[NSDate alloc] init];
    NSTimer *timer = [[NSTimer alloc] initWithFireDate:now
                                      interval:.01
                                      target:c
                                      selector:@selector(startIt:)
                                      userInfo:nil
                                      repeats:NO];
    [[NSRunLoop currentRunLoop] addTimer:timer forMode:NSDefaultRunLoopMode];

    return [view->ctx CGLContextObj];
}
