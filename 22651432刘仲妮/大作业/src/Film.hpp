#pragma once
#import <AVFoundation/AVFoundation.h>
#include <span>
#include <filesystem>
// Status >= 0 is the media clock, -1 indicates failure, -2 indicates completion.
@interface Film : NSObject
- (instancetype)initWithFile:(NSString*)file;
- (void)command:(int)op muted:(BOOL)muted;
- (double)read:(std::span<uint8_t>)pixels;
@end
