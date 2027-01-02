#import "Film.hpp"
#import <Accelerate/Accelerate.h>
#include <cmath>
@implementation Film {
    NSString* path;
    AVPlayer* player;
    AVPlayerItemVideoOutput* video;
    BOOL played, paused;
    double stamp;
}
- (instancetype)initWithFile:(NSString*)file {
    if ((self = [super init]))
        path = [file copy];
    return self;
}
- (void)command:(int)op muted:(BOOL)muted {
    if (op == 0) {
        [player pause];
        played = NO;
        paused = YES;
        stamp = 0;
        AVPlayerItem* item = [AVPlayerItem playerItemWithURL:[NSURL fileURLWithPath:path]];
        video = [[AVPlayerItemVideoOutput alloc] initWithPixelBufferAttributes:@{
            (id)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA),
            (id)kCVPixelBufferWidthKey : @1280,
            (id)kCVPixelBufferHeightKey : @720
        }];
        [item addOutput:video];
        player = [AVPlayer playerWithPlayerItem:item];
        player.volume = .78;
    }
    player.muted = muted;
    if (op == 1) {
        [player play];
        paused = NO;
    }
    if (op == 2) {
        [player pause];
        paused = YES;
    }
    if (op == 4) {
        [player pause];
        player = nil;
        video = nil;
    }
}
- (double)read:(std::span<uint8_t>)pixels {
    if (!player || pixels.size() != 1280 * 720 * 4 || player.status == AVPlayerStatusFailed ||
        player.currentItem.status == AVPlayerItemStatusFailed)
        return -1;
    auto t = player.currentTime;
    double clock = CMTimeGetSeconds(t);
    if (!std::isfinite(clock))
        return 0;
    if (!paused && clock >= 35.99)
        return -2;
    if (![video hasNewPixelBufferForItemTime:t])
        return played ? stamp : 0;
    CVPixelBufferRef buffer = [video copyPixelBufferForItemTime:t itemTimeForDisplay:nullptr];
    if (!buffer)
        return stamp;
    CVPixelBufferLockBaseAddress(buffer, kCVPixelBufferLock_ReadOnly);
    size_t w = CVPixelBufferGetWidth(buffer), h = CVPixelBufferGetHeight(buffer);
    if (w == 1280 && h == 720) {
        vImage_Buffer src{CVPixelBufferGetBaseAddress(buffer), h, w, CVPixelBufferGetBytesPerRow(buffer)};
        vImage_Buffer dst{pixels.data(), h, w, w * 4};
        const uint8_t order[] = {2, 1, 0, 3};
        vImagePermuteChannels_ARGB8888(&src, &dst, order, kvImageNoFlags);
        played = YES;
        stamp = std::max(.0001, clock);
    } else
        stamp = -1;
    CVPixelBufferUnlockBaseAddress(buffer, kCVPixelBufferLock_ReadOnly);
    CVPixelBufferRelease(buffer);
    return stamp;
}
@end
