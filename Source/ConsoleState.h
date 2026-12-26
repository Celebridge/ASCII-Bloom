#pragma once
#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>

static inline bool isUnlockedConsole(NSDictionary *session) {
    return [session[(__bridge NSString *)kCGSessionOnConsoleKey] boolValue] &&
           [session[(__bridge NSString *)kCGSessionLoginDoneKey] boolValue] &&
           ![session[@"CGSSessionScreenIsLocked"] boolValue];
}

static inline bool isUnlockedConsole() {
    return isUnlockedConsole(CFBridgingRelease(CGSessionCopyCurrentDictionary()));
}
