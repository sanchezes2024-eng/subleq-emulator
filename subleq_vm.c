#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#define MEM_WORDS (3U << 27)
#define FB_W 800
#define FB_H 512
#define FB_BYTES (FB_W * FB_H * 4)
#define FB_OFF ((0x60000000U - FB_BYTES) >> 2)

static int32_t *mem;
static volatile int running = 1, kq_h = 0, kq_t = 0;
static volatile int kq[256];

static void push_key(int c) {
    int n = (kq_h + 1) & 255;
    if (n != kq_t) { *(kq + kq_h) = c; kq_h = n; }
}
static int pop_key(void) {
    if (kq_h == kq_t) return 0;
    int c = *(kq + kq_t); kq_t = (kq_t + 1) & 255; return c;
}

static void *cpu_loop(void *arg) {
    (void)arg;
    uint32_t pc = 0, timer = 0;
    while (running) {
        int32_t ra = mem[pc++], a = (ra & 1) ? (mem[(uint32_t)ra >> 2] >> 2) : (ra >> 2);
        int32_t rb = mem[pc++], b = (rb & 1) ? (mem[(uint32_t)rb >> 2] >> 2) : (rb >> 2);
        int32_t rc = mem[pc++], c = (rc & 1) ? (mem[(uint32_t)rc >> 2] >> 2) : (rc >> 2);
        if (c == 0) { running = 0; break; }

        if (a == -1) mem[(uint32_t)b] = pop_key();
        else if (b == -1) { putchar((uint8_t)(mem[(uint32_t)a] & 0xFF)); fflush(stdout); }
        else {
            if (a == 64) {
                struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
                *(mem + 64) = (int32_t)ts.tv_sec; *(mem + 65) = (int32_t)((uint64_t)ts.tv_sec >> 32);
                *(mem + 66) = (int32_t)ts.tv_nsec; *(mem + 67) = (int32_t)((uint64_t)ts.tv_nsec >> 32);
            }
            int32_t res = (int32_t)((uint32_t)mem[(uint32_t)b] - (uint32_t)mem[(uint32_t)a]);
            mem[(uint32_t)b] = res;
            if (res <= 0) pc = (uint32_t)c;
            if (*(mem + 0) != 0 && ++timer > 800000) {
                *(mem + 1) = (int32_t)(pc << 2); pc = (uint32_t)(*(mem + 0)) >> 2; timer = 0;
            }
        }
    }
    return NULL;
}

/* Compact HID map: pairs of (OS_keycode, HID_scancode) */
static int map_hid(int kc, const uint8_t *tbl, int len) {
    for (int i = 0; i < len; i += 2) if (*(tbl + i) == kc) return *(tbl + i + 1);
    return 0;
}

#ifdef __APPLE__
#import <Cocoa/Cocoa.h>
static const uint8_t MAC_TBL[] = {
    0,4, 11,5, 8,6, 2,7, 14,8, 3,9, 5,10, 4,11, 34,12, 38,13, 40,14, 37,15, 46,16,
    45,17, 31,18, 35,19, 12,20, 15,21, 1,22, 17,23, 32,24, 9,25, 13,26, 7,27, 16,28, 6,29,
    18,30, 19,31, 20,32, 21,33, 23,34, 22,35, 26,36, 28,37, 25,38, 29,39, 36,40, 53,41,
    51,42, 48,43, 49,44, 27,45, 24,46, 33,47, 30,48, 42,49, 41,51, 39,52, 50,53, 43,54,
    47,55, 44,56, 124,79, 123,80, 125,81, 126,82, 59,224, 56,225, 58,226, 60,229
};
@interface FBView : NSView @end
@implementation FBView
- (void)drawRect:(NSRect)r {
    (void)r;
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef pv = CGDataProviderCreateWithData(NULL, mem + FB_OFF, FB_BYTES, NULL);
    CGImageRef im = CGImageCreate(FB_W, FB_H, 8, 32, FB_W * 4, cs,
        kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst, pv, NULL, false, kCGRenderingIntentDefault);
    if (im) { CGContextDrawImage(ctx, CGRectMake(0, 0, FB_W, FB_H), im); CGImageRelease(im); }
    CGDataProviderRelease(pv); CGColorSpaceRelease(cs);
}
@end
static void run_gui(void) {
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSRect fr = NSMakeRect(100, 100, FB_W, FB_H);
        NSWindow *w = [[NSWindow alloc] initWithContentRect:fr styleMask:7 backing:2 defer:NO];
        [w setTitle:@"ESI Linux tty0"];
        FBView *v = [[FBView alloc] initWithFrame:fr];
        [w setContentView:v]; [w makeKeyAndOrderFront:nil]; [app activateIgnoringOtherApps:YES];
        while (running && [w isVisible]) {
            NSEvent *e;
            while ((e = [app nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES])) {
                NSEventType t = [e type];
                if ((t == NSEventTypeKeyDown || t == NSEventTypeKeyUp) && ![e isARepeat]) {
                    int h = map_hid([e keyCode], MAC_TBL, sizeof(MAC_TBL));
                    if (h) push_key(t == NSEventTypeKeyDown ? h : -h);
                } else if (t == NSEventTypeFlagsChanged) {
                    int kc = [e keyCode], h = map_hid(kc, MAC_TBL, sizeof(MAC_TBL));
                    NSEventModifierFlags fl = [e modifierFlags];
                    int dn = (kc==56||kc==60) ? !!(fl&NSEventModifierFlagShift) : (kc==59) ? !!(fl&NSEventModifierFlagControl) : !!(fl&NSEventModifierFlagOption);
                    if (h) push_key(dn ? h : -h);
                }
                [app sendEvent:e];
            }
            [v setNeedsDisplay:YES]; usleep(16666);
        }
        running = 0;
    }
}
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
static const uint8_t X11_TBL[] = {
    30,4, 48,5, 46,6, 32,7, 18,8, 33,9, 34,10, 35,11, 23,12, 36,13, 37,14, 38,15, 50,16,
    49,17, 24,18, 25,19, 16,20, 19,21, 31,22, 20,23, 22,24, 47,25, 17,26, 45,27, 21,28, 44,29,
    2,30, 3,31, 4,32, 5,33, 6,34, 7,35, 8,36, 9,37, 10,38, 11,39, 28,40, 1,41,
    14,42, 15,43, 57,44, 12,45, 13,46, 26,47, 27,48, 43,49, 39,51, 40,52, 41,53, 51,54,
    52,55, 53,56, 106,79, 105,80, 108,81, 103,82, 29,224, 42,225, 56,226, 54,229
};
static void run_gui(void) {
    Display *d = XOpenDisplay(NULL); if (!d) return;
    int s = DefaultScreen(d);
    Window w = XCreateSimpleWindow(d, RootWindow(d, s), 100, 100, FB_W, FB_H, 1, 0, 0);
    XStoreName(d, w, "ESI Linux tty0");
    XSelectInput(d, w, KeyPressMask | KeyReleaseMask);
    Atom del = XInternAtom(d, "WM_DELETE_WINDOW", False); XSetWMProtocols(d, w, &del, 1);
    XMapWindow(d, w);
    GC gc = XCreateGC(d, w, 0, NULL);
    XImage *im = XCreateImage(d, DefaultVisual(d, s), 24, ZPixmap, 0, (char *)(mem + FB_OFF), FB_W, FB_H, 32, FB_W * 4);
    while (running) {
        while (XPending(d)) {
            XEvent e; XNextEvent(d, &e);
            if (e.type == ClientMessage) { running = 0; break; }
            if (e.type == KeyPress || e.type == KeyRelease) {
                int h = map_hid((int)e.xkey.keycode - 8, X11_TBL, sizeof(X11_TBL));
                if (h) push_key(e.type == KeyPress ? h : -h);
            }
        }
        XPutImage(d, w, gc, im, 0, 0, 0, 0, FB_W, FB_H); XFlush(d); usleep(16666);
    }
    im->data = NULL; XDestroyImage(im); XCloseDisplay(d);
}
#endif

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    FILE *f = fopen(*(argv + 1), "rb"); if (!f) return 1;
    mem = calloc(MEM_WORDS, 4); fread(mem, 4, MEM_WORDS, f); fclose(f);
    pthread_t th; pthread_create(&th, NULL, cpu_loop, NULL);
    run_gui(); running = 0; pthread_join(th, NULL); free(mem); return 0;
}
