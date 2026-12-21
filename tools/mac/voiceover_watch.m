// Only for ac_ios_voiceover.sh, never part of the extension: loaded beside the demo in the simulator, it writes down what iOS says VoiceOver did
// (an announcement was spoken to its end, the focus came to an element), and presses elements the way VoiceOver does.
#import <UIKit/UIKit.h>

static UIView* holder(UIView* v)
{
    if (v.accessibilityElements.count) return v;
    for (UIView* s in v.subviews) { UIView* h = holder(s); if (h) return h; }
    return nil;
}

static NSString* line(NSObject* e)
{
    return [NSString stringWithFormat:@"'%@' value '%@' hint '%@' traits %llx frame %@", e.accessibilityLabel, e.accessibilityValue, e.accessibilityHint, e.accessibilityTraits, NSStringFromCGRect(e.accessibilityFrame)];
}

__attribute__((constructor)) static void start(void)
{
    NSNotificationCenter* c = NSNotificationCenter.defaultCenter;
    [c addObserverForName:UIAccessibilityAnnouncementDidFinishNotification object:nil queue:nil usingBlock:^(NSNotification* n) {
        NSLog(@"VO: announcement '%@' spoken to the end: %@", n.userInfo[UIAccessibilityAnnouncementKeyStringValue], n.userInfo[UIAccessibilityAnnouncementKeyWasSuccessful]);
    }];
    [c addObserverForName:UIAccessibilityElementFocusedNotification object:nil queue:nil usingBlock:^(NSNotification* n) {
        NSLog(@"VO: focus on %@", line(n.userInfo[UIAccessibilityFocusedElementKey]));
    }];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 35 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        UIView* h = nil;
        for (UIWindow* w in UIApplication.sharedApplication.windows) if (!h) h = holder(w);
        NSLog(@"VO: %lu elements", (unsigned long)h.accessibilityElements.count);
        for (NSObject* e in h.accessibilityElements)
        {
            NSLog(@"VO:   %@", line(e));
            if ([e.accessibilityLabel isEqualToString:@"Music"] || [e.accessibilityLabel isEqualToString:@"Play online"]) NSLog(@"VO:   pressed: %d", [e accessibilityActivate]);
            if ([e.accessibilityLabel isEqualToString:@"Volume"]) [e accessibilityIncrement];
        }
    });
}
