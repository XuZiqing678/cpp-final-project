#import <Cocoa/Cocoa.h>

#include "../KitchenPlay.h"

#include <algorithm>
#include <chrono>
#include <cstdio>

using namespace restaurant;
using Clock = std::chrono::steady_clock;

static NSColor* rgb(unsigned color) {
    return [NSColor colorWithSRGBRed:(color >> 16 & 255) / 255.0
                              green:(color >> 8 & 255) / 255.0
                               blue:(color & 255) / 255.0 alpha:1];
}

static void paint(const Board& board, NSImage* baker) {
    for (const Tile& tile : board.tiles) {
        const Box& b = tile.box;
        if (tile.text.empty()) {
            [rgb(tile.color) setFill];
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(b.x, b.y, b.w, b.h)
                                             xRadius:tile.radius yRadius:tile.radius] fill];
            continue;
        }
        NSString* text = @(tile.text.c_str());
        NSString* family = tile.fontSize >= 24 ? @"PingFangSC-Semibold" : @"PingFangSC-Medium";
        NSFont* font = [NSFont fontWithName:family size:tile.fontSize];
        if (!font) font = [NSFont systemFontOfSize:tile.fontSize weight:NSFontWeightMedium];
        NSMutableDictionary* style = [@{ NSFontAttributeName:font,
            NSForegroundColorAttributeName:rgb(tile.color) } mutableCopy];
        NSSize size = [text sizeWithAttributes:style];
        if (size.width > b.w && b.w > 0) {
            style[NSFontAttributeName] = [font fontWithSize:tile.fontSize * b.w / size.width];
            size = [text sizeWithAttributes:style];
        }
        [text drawAtPoint:NSMakePoint(b.x + (b.w - size.width) / 2, b.y + (b.h - size.height) / 2)
           withAttributes:style];
    }
    const Box& chef = board.chefImage;
    if (baker && chef.w > 0) {
        // NSImage uses bottom-left source coordinates, unlike the sprite sheet.
        NSGraphicsContext* context = NSGraphicsContext.currentContext;
        NSImageInterpolation previous = context.imageInterpolation;
        context.imageInterpolation = NSImageInterpolationNone;
        [baker drawInRect:NSMakeRect(chef.x, chef.y, chef.w, chef.h)
                 fromRect:NSMakeRect(32 * board.chefColumn, 96 - 32 * board.chefRow, 32, 32)
                operation:NSCompositingOperationSourceOver fraction:1
           respectFlipped:YES hints:nil];
        context.imageInterpolation = previous;
    }
}

// For the preview's optional offscreen smoke test, use the same drawing path.
static bool snapshots(NSImage* baker, NSString* directory) {
    if (![[NSFileManager defaultManager] createDirectoryAtPath:directory
        withIntermediateDirectories:YES attributes:nil error:nil]) return false;
    KitchenPlay game;
    auto save = [&](NSString* name) {
        NSBitmapImageRep* bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
            pixelsWide:1280 pixelsHigh:720 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES
            isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
        NSGraphicsContext* target = [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
        CGContextRef context = target.CGContext;
        CGContextTranslateCTM(context, 0, 720);
        CGContextScaleCTM(context, 1, -1);
        [NSGraphicsContext saveGraphicsState];
        NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:context
                                                                                  flipped:YES];
        paint(game.draw(true), baker);
        [NSGraphicsContext restoreGraphicsState];
        return [[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
            writeToFile:[directory stringByAppendingPathComponent:name] atomically:YES];
    };
    if (!save(@"menu.png")) return false;
    game.press(Action::Market);
    if (!save(@"play.png")) return false;
    game.key(PlayKey::Right, true);
    for (int i = 0; i < 16; ++i) game.advance(1.0/30);
    if (!save(@"walk-right.png")) return false;
    game.key(PlayKey::Right, false);
    game.key(PlayKey::Pause, true);
    if (!save(@"pause.png")) return false;
    game.press(Action::Menu);
    game.press(Action::Night);
    return save(@"night.png");
}

@interface KitchenPreview : NSView <NSWindowDelegate> {
    KitchenPlay game;
    Clock::time_point last;
}
@property(nonatomic, strong) NSImage* baker;
@end

@implementation KitchenPreview
- (BOOL)isFlipped { return YES; }

- (void)tick {
    const auto now = Clock::now();
    if (game.board().session().state() == SessionState::Playing) {
        game.advance(std::chrono::duration<double>(now - last).count());
        [self setNeedsDisplay:YES];
    }
    last = now;
}

- (void)viewDidMoveToWindow {
    last = Clock::now();
}

- (NSRect)viewport {
    NSSize size = self.bounds.size;
    CGFloat scale = std::min(size.width / 1280, size.height / 720);
    return NSMakeRect((size.width - 1280 * scale) / 2, (size.height - 720 * scale) / 2,
                      1280 * scale, 720 * scale);
}

- (void)drawRect:(NSRect)dirty {
    [rgb(0x202e30) setFill];
    NSRectFill(self.bounds);
    NSRect rect = [self viewport];
    [NSGraphicsContext saveGraphicsState];
    NSRectClip(rect);
    NSAffineTransform* transform = [NSAffineTransform transform];
    [transform translateXBy:rect.origin.x yBy:rect.origin.y];
    [transform scaleBy:rect.size.width / 1280];
    [transform concat];
    paint(game.draw(true), self.baker);
    [NSGraphicsContext restoreGraphicsState];
}

- (void)mouseDown:(NSEvent*)event {
    NSPoint point = [self convertPoint:event.locationInWindow fromView:nil];
    NSRect rect = [self viewport];
    if (!NSPointInRect(point, rect)) return;
    [self tick];
    const Action action = game.draw(true).hit((point.x - rect.origin.x) * 1280 / rect.size.width,
                                              (point.y - rect.origin.y) * 720 / rect.size.height);
    game.press(action);
    [self setNeedsDisplay:YES];
}

static bool keyForEvent(NSEvent* event, PlayKey& key) {
    switch (event.keyCode) {
        case 0: key = PlayKey::Left; return true;
        case 2: key = PlayKey::Right; return true;
        case 13: key = PlayKey::Up; return true;
        case 1: key = PlayKey::Down; return true;
        case 3: key = PlayKey::Use; return true;
        case 53: key = PlayKey::Pause; return true;
        default: return false;
    }
}

- (BOOL)acceptsFirstResponder { return YES; }

- (void)keyDown:(NSEvent*)event {
    PlayKey key;
    if (!keyForEvent(event, key)) {
        [super keyDown:event];
        return;
    }
    [self tick];
    game.key(key, true);
    [self setNeedsDisplay:YES];
}

- (void)keyUp:(NSEvent*)event {
    PlayKey key;
    if (keyForEvent(event, key)) game.key(key, false);
    else [super keyUp:event];
}

- (void)windowDidResignKey:(NSNotification*)notification {
    game.clearInput();
    if (game.board().session().state() == SessionState::Playing) {
        game.press(Action::Pause);
        [self setNeedsDisplay:YES];
    }
}

- (void)windowWillClose:(NSNotification*)notification {
    [NSApp terminate:nil];
}
@end

int main(int argc, char** argv) {
    @autoreleasepool {
        NSString* bakerPath = [[NSBundle mainBundle] pathForResource:@"baker" ofType:@"png"
                                                         inDirectory:@"characters"];
        NSImage* baker = bakerPath ? [[NSImage alloc] initWithContentsOfFile:bakerPath] : nil;
        if (!baker) {
            std::fprintf(stderr, "找不到原版 Baker 素材。\n");
            return 1;
        }
        baker.size = NSMakeSize(192, 128);
        if (argc > 1) return snapshots(baker, @(argv[1])) ? 0 : 1;

        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        NSRect screen = [NSScreen mainScreen].visibleFrame;
        CGFloat width = std::min({1280.0, screen.size.width * 0.95, (screen.size.height - 60) * 16 / 9});
        NSRect frame = NSMakeRect(0, 0, width, width * 9 / 16);
        __attribute__((objc_precise_lifetime)) NSWindow* window = [[NSWindow alloc] initWithContentRect:frame
            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                      NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
            backing:NSBackingStoreBuffered defer:NO];
        window.releasedWhenClosed = NO;
        window.title = @"限时餐厅 · Baker 可玩版";
        window.contentMinSize = NSMakeSize(640, 360);
        KitchenPreview* view = [[KitchenPreview alloc] initWithFrame:frame];
        view.baker = baker;
        window.contentView = view;
        window.delegate = view;
        [window center];
        [window makeKeyAndOrderFront:nil];
        [window makeFirstResponder:view];
        [NSTimer scheduledTimerWithTimeInterval:1.0/30 repeats:YES block:^(NSTimer*) { [view tick]; }];
        [NSApp activateIgnoringOtherApps:YES];
        [NSApp run];
    }
}
