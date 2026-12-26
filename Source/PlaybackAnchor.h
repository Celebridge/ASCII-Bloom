#pragma once
#import <Foundation/Foundation.h>
#include "Playback.hpp"

// The host and controller each save the most recent *playing* line through
// media time. A paused controller may exit, so a zero rate is never restored.
// The record contains only a media second, a monotonic second and a rate.
static inline bool readPlaybackAnchor(Playback& clock,id record,double now,double rate) {
    if(![record isKindOfClass:NSArray.class] || [record count]!=3)return false;
    NSArray *a=record;
    for(id value in a)if(![value isKindOfClass:NSNumber.class])return false;
    double media=[a[0] doubleValue],epoch=[a[1] doubleValue],saved=[a[2] doubleValue];
    if(!(epoch>=0 && epoch<=now && fabs(media)<=1e10 && rate==saved &&
         (saved==.5 || saved==1. || saved==1.5)))return false;
    clock.sync(media,epoch,rate);
    return true;
}
static inline void savePlaybackAnchor(NSUserDefaults *prefs,double media,double epoch,double rate) {
    if(!(rate==.5 || rate==1 || rate==1.5))return;
    Playback prior;
    if(readPlaybackAnchor(prior,[prefs objectForKey:@"playbackAnchor"],epoch,rate) &&
       fabs(prior.cursor(epoch)-media)<.0001)return;
    [prefs setObject:@[@(media),@(epoch),@(rate)] forKey:@"playbackAnchor"];
}
