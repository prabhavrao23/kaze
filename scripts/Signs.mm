// Rebuild with clang++ -std=c++20 -fobjc-arc scripts/Signs.mm -framework Cocoa -o .build/signs &&
// .build/signs
#import <Cocoa/Cocoa.h>
#include <initializer_list>
int main() {
    @autoreleasepool {
        auto bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
                                                              pixelsWide:2048
                                                              pixelsHigh:2048
                                                           bitsPerSample:8
                                                         samplesPerPixel:4
                                                                hasAlpha:YES
                                                                isPlanar:NO
                                                          colorSpaceName:NSDeviceRGBColorSpace
                                                             bytesPerRow:8192
                                                            bitsPerPixel:32];
        NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
        CGContextRef c = NSGraphicsContext.currentContext.CGContext;
        auto paint = [](int rgb) {
            [[NSColor colorWithSRGBRed:((rgb >> 16) & 255) / 255.
                                 green:((rgb >> 8) & 255) / 255.
                                  blue:(rgb & 255) / 255.
                                 alpha:1] set];
        };
        auto box = [&](int x, int y, int w, int h, int r, int col) {
            paint(col);
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, y, w, h) xRadius:r yRadius:r] fill];
        };
        auto line = [&](NSString *str, int size, int x, int cy, int rgb) {
            NSFont *f =
                [NSFont fontWithName:@"HelveticaNeue-Bold" size:size] ?: [NSFont boldSystemFontOfSize:size];
            paint(rgb);
            auto color = [NSColor colorWithSRGBRed:((rgb >> 16) & 255) / 255.
                                             green:((rgb >> 8) & 255) / 255.
                                              blue:(rgb & 255) / 255.
                                             alpha:1];
            auto attrs = @{NSFontAttributeName : f, NSForegroundColorAttributeName : color};
            auto dims = [str sizeWithAttributes:attrs];
            [str drawAtPoint:NSMakePoint(x - dims.width * .5, cy - dims.height * .5) withAttributes:attrs];
        };
        auto fill = [&](int rgb, std::initializer_list<CGPoint> points) {
            NSBezierPath *path = [NSBezierPath bezierPath];
            for (auto p : points)
                if (path.empty)
                    [path moveToPoint:p];
                else
                    [path lineToPoint:p];
            [path closePath];
            paint(rgb);
            [path fill];
        };
        const int white = 0xfffdf1, black = 0x171a19, green = 0x09503c, gold = 0xffc12c;
        box(0, 0, 2048, 2048, 0, black);
        NSString *dest[] = {@"South Freeway", @"Gumtree Pass", @"Bay City",
                            @"Surf Coast",    @"Red Dust",     @"Sunset Downs"};
        NSString *codes[] = {@"M1", @"B62", @"A3", @"B100", @"C45", @"C51"};
        for (int i = 0; i < 6; i++) {
            CGContextSaveGState(c);
            CGContextTranslateCTM(c, (i % 2) * 1024, 2048 - (i / 2 + 1) * 320);
            box(0, 0, 1024, 320, 0, green);
            box(14, 13, 996, 294, 24, white);
            box(24, 23, 976, 274, 17, green);
            line(codes[i], i == 3 ? 69 : 77, 153, 178, gold);
            line(dest[i], i == 0 || i == 1 ? 72 : 79, 611, 179, white);
            for (int j : {100, 924}) {
                CGContextSaveGState(c);
                CGContextTranslateCTM(c, j, 85);
                fill(white, {{-10, -38}, {10, -38}, {10, 10}, {40, 10}, {0, 48}, {-40, 10}, {-10, 10}});
                CGContextRestoreGState(c);
            }
            box(202, 74, 620, 4, 0, 0xe0ecda);
            CGContextRestoreGState(c);
        }
        for (int i = 0; i < 8; i++) {
            CGContextSaveGState(c);
            CGContextTranslateCTM(c, (i % 4) * 512, 2048 - 960 - 512 * (i / 4 + 1));
            if (i < 4) {
                box(0, 0, 512, 512, 0, white);
                for (int inset : {18, 61}) {
                    paint(inset == 18 ? 0xd41a21 : white);
                    [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(inset, inset, 512 - 2 * inset,
                                                                       512 - 2 * inset)] fill];
                }
                line(@[ @"50", @"60", @"80", @"100" ][i], i == 3 ? 184 : 229, 256, 266, black);
            } else if (i == 6) {
                box(0, 0, 512, 512, 0, white);
                line(@"2P", 222, 256, 335, green);
                line(@"8 AM – 6 PM", 61, 256, 151, green);
                fill(green, {{39, 70},
                             {101, 102},
                             {101, 79},
                             {412, 79},
                             {412, 102},
                             {475, 70},
                             {412, 38},
                             {412, 61},
                             {101, 61},
                             {101, 38}});
            } else {
                box(0, 0, 512, 512, 0, gold);
                box(12, 12, 488, 488, 20, black);
                box(29, 29, 454, 454, 12, gold);
                if (i == 7) {
                    box(225, 64, 62, 380, 0, black);
                    box(84, 226, 344, 60, 0, black);
                } else {
                    if (i == 5) {
                        CGContextTranslateCTM(c, 512, 0);
                        CGContextScaleCTM(c, -1, 1);
                    }
                    fill(black, {{60, 258},
                                 {252, 448},
                                 {252, 346},
                                 {372, 346},
                                 {400, 328},
                                 {400, 66},
                                 {316, 66},
                                 {316, 264},
                                 {252, 264},
                                 {252, 163}});
                }
            }
            CGContextRestoreGState(c);
        }
        return [[bitmap representationUsingType:NSBitmapImageFileTypePNG
                                     properties:@{}] writeToFile:@"assets/signs.png" atomically:YES]
                   ? 0
                   : 1;
    }
}
