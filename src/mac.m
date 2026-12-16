// The macOS side: borderless see-through panels, the desktop as the window
// server lists it, a menu bar icon, AVAudioPlayer sound and a LaunchAgent for
// starting at login. Everything else is shared with Windows; see plat.h.
//
// Built without ARC: the objects here live as long as the app, or are
// released by hand where they do not.
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <AVFoundation/AVFoundation.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
// MacTypes.h, which Cocoa brings in, already has an enum constant called
// outline. The shared drawing function of that name is not used here.
#define outline gfx_outline_unused
#include "plat.h"
#include "sound.h"
#include "save.h"
#include "words.h"
#undef outline

#define SHOW_BURROW @"io.github.dani-uiu.tomcoonery.show-burrow"

// Cocoa puts y = 0 at the bottom of the main screen; the shared code wants it
// at the top, as Windows and CGWindowList have it.
static CGFloat top_h;                                   // height of the screen with the menu bar
static void measure_screens(void) { NSArray *s = [NSScreen screens]; top_h = s.count ? [s[0] frame].size.height : 0; }
static Area area_of(NSRect r) { return (Area){ (float)r.origin.x, (float)(top_h - r.origin.y - r.size.height), (float)(r.origin.x + r.size.width), (float)(top_h - r.origin.y) }; }

// ---- windows we draw into ---------------------------------------------------

@class TCPanel;
struct PlatWin {
    TCPanel *panel; CALayer *layer;
    int kind; PlatHandler on;
    u32 *px; int pw, ph, k;                             // what is on screen, in art pixels, for hit testing
    bool pressed, ctrl_click, over, lost, hiding;               // lost: you clicked elsewhere since it took focus
};

static CGColorSpaceRef srgb;
static PlatWin *wins[16]; static int nwins;

static NSCursor *cursor_of(int c) { return c == CUR_HAND ? [NSCursor pointingHandCursor] : c == CUR_MOVE ? [NSCursor closedHandCursor] : [NSCursor arrowCursor]; }

// Once the menu or the burrow goes away, the app you were using gets the
// keyboard back (Windows does this by itself).
@interface TCFocus : NSObject @end
@implementation TCFocus
+ (void)handBack {
    if (![NSApp isActive]) return;
    for (int i = 0; i < nwins; i++) if (wins[i]->kind != PW_PET && [wins[i]->panel isVisible]) return;
    [NSApp deactivate];
}
@end
static void hand_back_later(void) { [TCFocus performSelector:@selector(handBack) withObject:nil afterDelay:0]; }

@interface TCView : NSView { @public PlatWin *pw; NSTrackingArea *track; } @end
@interface TCPanel : NSPanel { @public PlatWin *pw; } @end

static void deliver(PlatWin *w, int type, NSEvent *ev, TCView *v) {
    PlatEvent e = { type, 0, 0, 0, 0 };
    if (ev && v) { NSPoint p = [v convertPoint:[ev locationInWindow] fromView:nil]; e.x = (float)p.x; e.y = (float)p.y; }
    w->on(w, &e);
}
static void update_cursor(PlatWin *w) { PlatEvent e = { EV_CURSOR, 0, 0, 0, 0 }; [cursor_of(w->on(w, &e)) set]; }

@implementation TCView
- (void)dealloc { [track release]; [super dealloc]; }
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { (void)e; return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (void)updateTrackingAreas {
    if (track) { [self removeTrackingArea:track]; [track release]; }
    track = [[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited | NSTrackingCursorUpdate |
                                                    NSTrackingActiveAlways | NSTrackingInVisibleRect owner:self userInfo:nil];
    [self addTrackingArea:track];
    [super updateTrackingAreas];
}
- (void)mouseDown:(NSEvent *)e {
    if (!pw) return;
    pw->pressed = true;
    if ((pw->ctrl_click = ([e modifierFlags] & NSEventModifierFlagControl) != 0)) return;    // a one-button right-click
    deliver(pw, EV_DOWN, e, self); if (pw) update_cursor(pw);
}
- (void)mouseDragged:(NSEvent *)e { if (pw && !pw->ctrl_click) { deliver(pw, EV_MOVE, e, self); if (pw) update_cursor(pw); } }
- (void)mouseMoved:(NSEvent *)e { if (pw) { deliver(pw, EV_MOVE, e, self); if (pw) update_cursor(pw); } }
- (void)mouseUp:(NSEvent *)e {
    if (!pw) return;
    pw->pressed = false;
    PlatWin *w = pw;
    if (w->ctrl_click) { w->ctrl_click = false; deliver(w, EV_RUP, e, self); return; }
    deliver(w, EV_UP, e, self);                            // may free the window: do not touch w after this
}
- (void)rightMouseDown:(NSEvent *)e { (void)e; }
- (void)rightMouseUp:(NSEvent *)e { if (pw) deliver(pw, EV_RUP, e, self); }
- (void)mouseExited:(NSEvent *)e { (void)e; if (pw && !pw->pressed) { pw->over = false; deliver(pw, EV_LEAVE, nil, nil); } }
- (void)cursorUpdate:(NSEvent *)e { (void)e; if (pw) update_cursor(pw); }
- (void)keyDown:(NSEvent *)ev {
    if (!pw) return;
    PlatWin *w = pw; PlatEvent e = { EV_KEY, 0, 0, 0, 0 };
    NSEventModifierFlags mods = [ev modifierFlags];
    if (mods & NSEventModifierFlagCommand) {
        NSString *c = [ev charactersIgnoringModifiers];
        if ([c isEqualToString:@"w"]) { e.type = EV_CLOSE; w->on(w, &e); }
        return;
    }
    switch ([ev keyCode]) {
    case 53: e.key = KEY_ESC; break;
    case 126: e.key = KEY_UP; break;
    case 125: e.key = KEY_DOWN; break;
    case 123: e.key = KEY_LEFT; break;
    case 124: e.key = KEY_RIGHT; break;
    case 48: e.key = mods & NSEventModifierFlagShift ? KEY_BACKTAB : KEY_TAB; break;
    case 36: case 76: e.key = KEY_ENTER; break;
    case 49: e.key = KEY_SPACE; break;
    }
    if (e.key) { w->on(w, &e); if (!pw) return; }       // Esc may have closed us
    NSString *s = [ev characters];
    for (NSUInteger i = 0; i < s.length && pw; i++) {
        unichar c = [s characterAtIndex:i];
        if (c >= 0xF700 && c <= 0xF8FF) continue;       // arrows and function keys
        e.type = EV_CHAR; e.key = 0;
        e.ch = c == 0x7F ? 8 : c == 3 ? '\r' : c;
        w->on(w, &e);
    }
}
@end

@implementation TCPanel
- (BOOL)canBecomeKeyWindow { return pw && pw->kind != PW_PET; }
- (BOOL)canBecomeMainWindow { return pw && pw->kind == PW_DEN; }
- (NSRect)constrainFrameRect:(NSRect)r toScreen:(NSScreen *)s { (void)s; return r; }   // he may hang off the edge
- (void)resignKeyWindow { [super resignKeyWindow]; if (pw && !pw->hiding) { pw->lost = true; deliver(pw, EV_UNFOCUS, nil, nil); } }
@end

PlatWin *pw_new(int kind, PlatHandler on, const char *title) {
    PlatWin *w = calloc(1, sizeof *w);
    w->kind = kind; w->on = on;
    NSWindowStyleMask style = NSWindowStyleMaskBorderless | (kind == PW_PET ? NSWindowStyleMaskNonactivatingPanel : 0);
    TCPanel *p = [[TCPanel alloc] initWithContentRect:NSMakeRect(0, 0, 1, 1) styleMask:style backing:NSBackingStoreBuffered defer:NO];
    p->pw = w;
    p.opaque = NO; p.backgroundColor = [NSColor clearColor]; p.hasShadow = NO;
    p.hidesOnDeactivate = NO; p.releasedWhenClosed = NO; p.floatingPanel = kind != PW_DEN;
    p.level = kind == PW_PET ? NSFloatingWindowLevel : kind == PW_MENU ? NSPopUpMenuWindowLevel : NSNormalWindowLevel;
    p.collectionBehavior = kind == PW_DEN ? NSWindowCollectionBehaviorMoveToActiveSpace
        : NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle;
    if (kind == PW_PET) p.becomesKeyOnlyIfNeeded = YES;
    p.title = [NSString stringWithUTF8String:title ? title : ""];

    TCView *v = [[TCView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)];
    v->pw = w;
    CALayer *l = [CALayer layer];
    l.magnificationFilter = kCAFilterNearest; l.minificationFilter = kCAFilterNearest;
    l.contentsGravity = kCAGravityResize; l.anchorPoint = CGPointZero;
    v.layer = l; v.wantsLayer = YES;                    // layer-hosting: we own what the layer shows
    v.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    p.contentView = v; [p makeFirstResponder:v];
    [v release];
    w->panel = p; w->layer = l;
    if (nwins < 16) wins[nwins++] = w;
    return w;
}

void pw_free(PlatWin *w) {
    for (int i = 0; i < nwins; i++) if (wins[i] == w) { wins[i] = wins[--nwins]; break; }
    TCPanel *p = w->panel;
    ((TCView *)p.contentView)->pw = 0; p->pw = 0;
    [p orderOut:nil];
    [p autorelease];                                    // we may be inside one of its events
    if (w->kind != PW_PET) hand_back_later();
    free(w->px); free(w);
}

static CGImageRef image_of(const u32 *px, int w, int h, int scale) {
    // 0xAARRGGBB in a little-endian word is B, G, R, A in memory
    size_t n = (size_t)w * scale * h * scale * 4;
    u32 *copy = malloc(n);
    for (int y = 0; y < h * scale; y++) for (int x = 0; x < w * scale; x++) copy[y * w * scale + x] = px[(y / scale) * w + x / scale];
    CFDataRef data = CFDataCreateWithBytesNoCopy(0, (const UInt8 *)copy, n, kCFAllocatorMalloc);
    CGDataProviderRef dp = CGDataProviderCreateWithCFData(data);
    CGImageRef img = CGImageCreate(w * scale, h * scale, 8, 32, (size_t)w * scale * 4, srgb, kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst,
                                   dp, 0, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(dp); CFRelease(data);
    return img;
}

void pw_show(PlatWin *w, const Canvas *c, Box b, int k, int x, int y) {
    int aw = b.x1 - b.x0, ah = b.y1 - b.y0;
    if (aw <= 0 || ah <= 0) return;
    if (aw * ah > w->pw * w->ph || !w->px) { free(w->px); w->px = malloc((size_t)aw * ah * 4); }
    for (int j = 0; j < ah; j++) memcpy(w->px + j * aw, c->px + (b.y0 + j) * c->w + b.x0, (size_t)aw * 4);
    w->pw = aw; w->ph = ah; w->k = k;
    CGImageRef img = image_of(w->px, aw, ah, 1);        // the layer scales it up, pixel for pixel
    NSRect fr = NSMakeRect(x, top_h - y - ah * k, aw * k, ah * k);
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    if (!NSEqualRects(fr, [w->panel frame])) [w->panel setFrame:fr display:NO];
    w->layer.frame = CGRectMake(0, 0, aw * k, ah * k);
    w->layer.contents = (id)img;
    [CATransaction commit];
    CGImageRelease(img);
    if (![w->panel isVisible]) [w->panel orderFrontRegardless];
}
void pw_move(PlatWin *w, int x, int y) { [w->panel setFrameOrigin:NSMakePoint(x, top_h - y - [w->panel frame].size.height)]; }
void pw_pos(PlatWin *w, int *x, int *y) { NSRect r = [w->panel frame]; *x = (int)lround(r.origin.x); *y = (int)lround(top_h - r.origin.y - r.size.height); }
void pw_hide(PlatWin *w) {
    if (![w->panel isVisible] || w->hiding) return;
    w->hiding = true; [w->panel orderOut:nil]; w->hiding = false;      // losing focus here must not hide it again
    w->over = false;
    if (w->kind != PW_PET) hand_back_later();
}
bool pw_visible(PlatWin *w) { return [w->panel isVisible]; }
void pw_focus(PlatWin *w) {
    w->lost = false;
    if ([NSApp respondsToSelector:@selector(activate)]) [NSApp performSelector:@selector(activate)];
    else [NSApp activateIgnoringOtherApps:YES];
    [w->panel makeKeyAndOrderFront:nil];
    [w->panel makeFirstResponder:w->panel.contentView];
}
// macOS may decline to bring us forward, so the menu counts as focused until
// you click somewhere else, not only while it is the key window.
bool pw_focused(PlatWin *w) { return [w->panel isVisible] && !w->lost; }
void pw_raise(PlatWin *w) { if ([w->panel isVisible]) [w->panel orderFrontRegardless]; }
void pw_title(PlatWin *w, const char *utf8) { w->panel.title = [NSString stringWithUTF8String:utf8]; }

// Clicks go through wherever nothing is drawn, as they do on Windows.
static void hit_test(void) {
    float cx, cy; plat_cursor(&cx, &cy);
    for (int i = 0; i < nwins; i++) {
        PlatWin *w = wins[i];
        if (![w->panel isVisible] || !w->px) continue;
        if (w->pressed && !([NSEvent pressedMouseButtons] & 1)) {                // let go somewhere we never heard about
            w->pressed = w->ctrl_click = false;
            deliver(w, EV_CANCEL, nil, nil);
            if (i >= nwins || wins[i] != w) continue;
        }
        int x, y; pw_pos(w, &x, &y);
        int ax = (int)floorf((cx - x) / w->k), ay = (int)floorf((cy - y) / w->k);
        bool over = w->pressed || (ax >= 0 && ay >= 0 && ax < w->pw && ay < w->ph && (w->px[ay * w->pw + ax] >> 24));
        if (over != !w->panel.ignoresMouseEvents) w->panel.ignoresMouseEvents = !over;
        if (w->over && !over) deliver(w, EV_LEAVE, nil, nil);
        if (!w->over && over) update_cursor(w);
        w->over = over;
    }
}

// ---- the desktop ------------------------------------------------------------

int plat_monitors(Area *work, int max) {
    int n = 0;
    for (NSScreen *s in [NSScreen screens]) if (n < max) work[n++] = area_of([s visibleFrame]);
    return n;
}

static bool furniture(NSDictionary *d, pid_t me) {
    if ([d[(id)kCGWindowLayer] intValue] != 0) return false;            // ordinary windows only: no Dock, menus or overlays
    if ([d[(id)kCGWindowOwnerPID] intValue] == me) return false;
    if (d[(id)kCGWindowAlpha] && [d[(id)kCGWindowAlpha] doubleValue] < .05) return false;   // invisible overlays are not furniture
    return true;
}
static bool bounds_of(NSDictionary *d, Area *out) {
    CGRect r;
    if (!CGRectMakeWithDictionaryRepresentation((CFDictionaryRef)d[(id)kCGWindowBounds], &r)) return false;
    if (r.size.width < 40 || r.size.height < 40) return false;          // helper slivers
    *out = (Area){ (float)r.origin.x, (float)r.origin.y, (float)(r.origin.x + r.size.width), (float)(r.origin.y + r.size.height) };
    return true;
}

int plat_windows(PlatWindow *out, int max) {
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    if (!list) return 0;
    pid_t me = getpid(); int n = 0;
    for (NSDictionary *d in (NSArray *)list) {                          // front to back
        Area r;
        if (n < max && furniture(d, me) && bounds_of(d, &r)) out[n++] = (PlatWindow){ r, (intptr_t)[d[(id)kCGWindowNumber] unsignedIntValue] };
    }
    CFRelease(list);
    return n;
}

// He asks about the window under him every tick, and sometimes about many at
// once, so answers are kept for a few milliseconds.
bool plat_window_rect(intptr_t wid, Area *out) {
    static struct { intptr_t id; double t; bool ok; Area r; } memo[32];
    double now = plat_now();
    int slot = (int)((uintptr_t)wid % 32);
    if (memo[slot].id == wid && now - memo[slot].t < .008) { *out = memo[slot].r; return memo[slot].ok; }
    bool ok = false; Area r = { 0 };
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionIncludingWindow, (CGWindowID)wid);
    if (list) {
        if (CFArrayGetCount(list) > 0) {
            NSDictionary *d = ((NSArray *)list)[0];
            ok = [d[(id)kCGWindowIsOnscreen] boolValue] && bounds_of(d, &r);   // gone off screen: minimised, hidden or another Space
        }
        CFRelease(list);
    }
    memo[slot].id = wid; memo[slot].t = now; memo[slot].ok = ok; memo[slot].r = r;
    *out = r;
    return ok;
}

float plat_scale_at(float x, float y) { (void)x; (void)y; return 1; }   // points already are

static NSScreen *screen_near(float x, float y) {
    NSScreen *best = [NSScreen mainScreen]; float bd = 1e30f;
    for (NSScreen *s in [NSScreen screens]) {
        Area a = area_of([s frame]);
        float dx = x < a.x0 ? a.x0 - x : x > a.x1 ? x - a.x1 : 0, dy = y < a.y0 ? a.y0 - y : y > a.y1 ? y - a.y1 : 0;
        if (dx * dx + dy * dy < bd) { bd = dx * dx + dy * dy; best = s; }
    }
    return best;
}
Area plat_work_at(float x, float y) { return area_of([screen_near(x, y) visibleFrame]); }

// A game, video or slideshow: the app in front has a window covering a whole screen.
bool plat_presenting(void) {
    NSRunningApplication *front = [[NSWorkspace sharedWorkspace] frontmostApplication];
    if (!front || [front processIdentifier] == getpid() || [[front bundleIdentifier] isEqualToString:@"com.apple.finder"]) return false;
    pid_t pid = [front processIdentifier]; bool full = false;
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    if (!list) return false;
    for (NSDictionary *d in (NSArray *)list) {
        int layer = [d[(id)kCGWindowLayer] intValue];
        if ([d[(id)kCGWindowOwnerPID] intValue] != pid || layer < 0 || layer >= CGWindowLevelForKey(kCGScreenSaverWindowLevelKey)) continue;
        CGRect r;
        if (!CGRectMakeWithDictionaryRepresentation((CFDictionaryRef)d[(id)kCGWindowBounds], &r)) continue;
        for (NSScreen *s in [NSScreen screens]) {
            Area m = area_of([s frame]);
            if (r.origin.x <= m.x0 && r.origin.y <= m.y0 && r.origin.x + r.size.width >= m.x1 && r.origin.y + r.size.height >= m.y1) full = true;
        }
        if (full) break;
    }
    CFRelease(list);
    return full;
}

void plat_cursor(float *x, float *y) { NSPoint p = [NSEvent mouseLocation]; *x = (float)p.x; *y = (float)(top_h - p.y); }
int plat_hour(void) { time_t t = time(0); struct tm tm; localtime_r(&t, &tm); return tm.tm_hour; }
double plat_now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }
unsigned plat_ms(void) { return (unsigned)(uint64_t)(plat_now() * 1000); }
int lang_guess(void) { NSString *l = [[NSLocale preferredLanguages] firstObject]; return l && [l hasPrefix:@"es"]; }

// ---- the menu bar icon --------------------------------------------------------

static NSStatusItem *status;

// Pixel art for the menu bar, drawn at two device pixels per art pixel.
static NSImage *tiny_icon(void) {
    static u32 px[18 * 18]; Canvas c = { 18, 18, px };
    app_tray_picture(&c);
    CGImageRef img = image_of(px, 18, 18, 2);
    NSImage *im = [[[NSImage alloc] initWithCGImage:img size:NSMakeSize(18, 18)] autorelease];
    CGImageRelease(img);
    return im;
}

@interface TCStatus : NSObject @end
@implementation TCStatus
- (void)clicked:(id)sender {
    (void)sender;
    NSEvent *e = [NSApp currentEvent];
    if ([e type] == NSEventTypeRightMouseUp || ([e modifierFlags] & NSEventModifierFlagControl)) app_tray_menu();
    else app_tray_click();
}
@end

void plat_tray_tip(const char *utf8) {
    static TCStatus *target;
    if (!status) {
        status = [[[NSStatusBar systemStatusBar] statusItemWithLength:NSSquareStatusItemLength] retain];
        target = [[TCStatus alloc] init];
        NSImage *icon = [[NSBundle mainBundle] imageForResource:@"tomcoonery"];
        if (icon) { icon = [[icon copy] autorelease]; icon.size = NSMakeSize(16, 16); }   // 16 pt has exact 1x and 2x pictures
        status.button.image = icon ? icon : tiny_icon();
        status.button.imageScaling = NSImageScaleNone;
        status.button.target = target; status.button.action = @selector(clicked:);
        [status.button sendActionOn:NSEventMaskLeftMouseUp | NSEventMaskRightMouseUp];
    }
    status.button.toolTip = [NSString stringWithUTF8String:utf8];
}

// ---- sound ------------------------------------------------------------------

// Each noise is a little WAV file in memory, played by its own player.
static AVAudioPlayer *voice[4];

void sound_tick(void) {
    for (int i = 0; i < 4; i++) if (voice[i] && ![voice[i] isPlaying]) { [voice[i] release]; voice[i] = nil; }
}
void sound_stop(void) {
    for (int i = 0; i < 4; i++) if (voice[i]) { [voice[i] stop]; [voice[i] release]; voice[i] = nil; }
}
static void le32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static void le16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

void sound_play(int which, int volume) {
    if (!volume) return;
    sound_tick();
    for (int i = 0; i < 4; i++) if (!voice[i]) {
        int n = 0;
        int16_t *pcm = sound_render(which, &n);
        if (!pcm) return;
        if (volume == 1) for (int k = 0; k < n; k++) pcm[k] = (int16_t)(pcm[k] * 3 / 10);
        uint32_t bytes = (uint32_t)n * 2;
        NSMutableData *wav = [NSMutableData dataWithLength:44 + bytes];
        uint8_t *h = [wav mutableBytes];
        memcpy(h, "RIFF", 4); le32(h + 4, 36 + bytes); memcpy(h + 8, "WAVEfmt ", 8);
        le32(h + 16, 16); le16(h + 20, 1); le16(h + 22, 1); le32(h + 24, RATE); le32(h + 28, RATE * 2); le16(h + 32, 2); le16(h + 34, 16);
        memcpy(h + 36, "data", 4); le32(h + 40, bytes);
        for (int k = 0; k < n; k++) le16(h + 44 + k * 2, (uint16_t)pcm[k]);
        free(pcm);
        voice[i] = [[AVAudioPlayer alloc] initWithData:wav error:nil];
        if (![voice[i] play]) { [voice[i] release]; voice[i] = nil; }
        return;
    }
}

// ---- files and starting at login ---------------------------------------------------

static NSString *home_dir(bool make) {
    NSArray *dirs = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
    if (!dirs.count) return nil;
    NSString *d = [dirs[0] stringByAppendingPathComponent:@"Tomcoonery"];
    if (make) [[NSFileManager defaultManager] createDirectoryAtPath:d withIntermediateDirectories:YES attributes:nil error:nil];
    return d;
}
bool plat_save_path(char *out, size_t n, bool make) {
    NSString *d = home_dir(make);
    if (!d) return false;
    const char *p = [[d stringByAppendingPathComponent:@"raccoon.ini"] fileSystemRepresentation];
    if (strlen(p) + 1 > n) return false;
    memcpy(out, p, strlen(p) + 1);
    return true;
}
FILE *plat_fopen(const char *utf8, const char *mode) { return fopen(utf8, mode); }
void plat_replace(const char *from, const char *to) { rename(from, to); }

static NSString *agent_path(void) { return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/LaunchAgents/io.github.dani-uiu.tomcoonery.plist"]; }
bool autostart_get(void) { return [[NSFileManager defaultManager] fileExistsAtPath:agent_path()]; }
void autostart_set(bool on) {
    NSString *p = agent_path();
    if (!on) { [[NSFileManager defaultManager] removeItemAtPath:p error:nil]; return; }
    // "open -b" finds the app wherever it has been moved to since
    NSString *bid = [[NSBundle mainBundle] bundleIdentifier];
    NSArray *args = bid ? @[ @"/usr/bin/open", @"-b", bid ] : @[ [[NSBundle mainBundle] executablePath] ];
    NSDictionary *plist = @{ @"Label": @"io.github.dani-uiu.tomcoonery", @"ProgramArguments": args, @"RunAtLoad": [NSNumber numberWithBool:YES], @"ProcessType": @"Interactive" };
    [[NSFileManager defaultManager] createDirectoryAtPath:[p stringByDeletingLastPathComponent] withIntermediateDirectories:YES attributes:nil error:nil];
    [plist writeToFile:p atomically:YES];
}

// ---- main -------------------------------------------------------------------

@interface TCApp : NSObject <NSApplicationDelegate> { bool ended; } @end
@implementation TCApp
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    (void)n;
    measure_screens();
    NSNotificationCenter *c = [NSNotificationCenter defaultCenter];
    [c addObserver:self selector:@selector(screens:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    [[[NSWorkspace sharedWorkspace] notificationCenter] addObserver:self selector:@selector(desktop:) name:NSWorkspaceActiveSpaceDidChangeNotification object:nil];
    [[NSDistributedNotificationCenter defaultCenter] addObserver:self selector:@selector(burrow:) name:SHOW_BURROW object:nil];
    // a click that goes to another app closes the menu, as it would on Windows
    [NSEvent addGlobalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown | NSEventMaskOtherMouseDown handler:^(NSEvent *e) {
        (void)e;
        for (int i = 0; i < nwins; i++) if (wins[i]->kind == PW_MENU && [wins[i]->panel isVisible]) { wins[i]->lost = true; deliver(wins[i], EV_UNFOCUS, nil, nil); break; }
    }];
    app_start();
    [self tick];
}
- (void)tick {
    double wait = app_tick();
    hit_test();
    if (!app_running()) { [self end]; [NSApp terminate:nil]; return; }
    NSTimer *t = [NSTimer timerWithTimeInterval:wait target:self selector:@selector(fire:) userInfo:nil repeats:NO];
    t.tolerance = wait * .1;
    [[NSRunLoop currentRunLoop] addTimer:t forMode:NSRunLoopCommonModes];
}
- (void)fire:(NSTimer *)t { (void)t; [self tick]; }
- (void)end { if (!ended) { ended = true; app_end(); } }
- (void)screens:(NSNotification *)n { (void)n; measure_screens(); app_desktop_changed(); }
- (void)desktop:(NSNotification *)n { (void)n; app_desktop_changed(); }
- (void)burrow:(NSNotification *)n { (void)n; app_tray_click(); }
- (BOOL)applicationShouldHandleReopen:(NSApplication *)a hasVisibleWindows:(BOOL)v { (void)a; (void)v; app_tray_click(); return NO; }
- (void)applicationWillTerminate:(NSNotification *)n { (void)n; [self end]; }
@end

int main(int argc, const char **argv) {
    (void)argc; (void)argv;
    @autoreleasepool {
        // one raccoon at a time: a second launch just opens the burrow
        NSString *dir = home_dir(true);
        int lock = dir ? open([[dir stringByAppendingPathComponent:@".running"] fileSystemRepresentation], O_RDWR | O_CREAT, 0644) : -1;
        if (lock >= 0 && flock(lock, LOCK_EX | LOCK_NB) != 0) {
            [[NSDistributedNotificationCenter defaultCenter] postNotificationName:SHOW_BURROW object:nil userInfo:nil deliverImmediately:YES];
            return 0;
        }
        srgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyAccessory];   // no Dock icon: he lives in the menu bar
        TCApp *d = [[TCApp alloc] init];
        app.delegate = d;
        [app run];
    }
    return 0;
}
