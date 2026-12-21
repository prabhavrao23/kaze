#include <initializer_list>
#import <Cocoa/Cocoa.h>
int main(int argc, char **argv) {
    @autoreleasepool {
        NSString *folder = [NSString stringWithUTF8String:argv[1]];
        NSMutableData *icon = [NSMutableData dataWithLength:8];
        const char *types[] = {"icp4", "ic11", "icp5", "ic12", "ic07",
                               "ic13", "ic08", "ic14", "ic09", "ic10"};
        int index = 0;
        for (int size : {16, 32, 128, 256, 512})
            for (int scale : {1, 2}) {
                int n = size * scale;
                auto bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
                                                                      pixelsWide:n
                                                                      pixelsHigh:n
                                                                   bitsPerSample:8
                                                                 samplesPerPixel:4
                                                                        hasAlpha:YES
                                                                        isPlanar:NO
                                                                  colorSpaceName:NSDeviceRGBColorSpace
                                                                     bytesPerRow:n * 4
                                                                    bitsPerPixel:32];
                NSGraphicsContext.currentContext =
                    [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
                CGContextRef c = NSGraphicsContext.currentContext.CGContext;
                CGContextScaleCTM(c, n / 1024., n / 1024.);
                NSBezierPath *path = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(65, 65, 894, 894)
                                                                     xRadius:201
                                                                     yRadius:201];
                [[NSColor colorWithCalibratedRed:.038 green:.081 blue:.133 alpha:1] setFill];
                [path fill];
                [path addClip];
                for (int i = 0; i < 3; i++) {
                    float x = 146 + i * 181;
                    NSBezierPath *bar = [NSBezierPath bezierPath];
                    [bar moveToPoint:NSMakePoint(x, 286)];
                    [bar lineToPoint:NSMakePoint(x + 223, 738)];
                    [bar lineToPoint:NSMakePoint(x + 354, 738)];
                    [bar lineToPoint:NSMakePoint(x + 131, 286)];
                    [bar closePath];
                    [[NSColor colorWithCalibratedRed:.87 green:1 blue:.254 alpha:1] setFill];
                    [bar fill];
                }
                NSData *png = [bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
                uint32_t length = CFSwapInt32HostToBig((uint32_t)png.length + 8);
                [icon appendBytes:types[index++] length:4];
                [icon appendBytes:&length length:4];
                [icon appendData:png];
            }
        memcpy(icon.mutableBytes, "icns", 4);
        ((uint32_t *)icon.mutableBytes)[1] = CFSwapInt32HostToBig((uint32_t)icon.length);
        if (![icon writeToFile:folder atomically:YES])
            return 1;
    }
}
