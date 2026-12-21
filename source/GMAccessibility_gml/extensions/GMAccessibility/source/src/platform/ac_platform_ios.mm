// iOS: VoiceOver through UIAccessibility. The elements belong to the view that the game draws in
#import <MediaAccessibility/MediaAccessibility.h>
#import <UIKit/UIKit.h>

#include "ac_apple.h"

using namespace ac;

@interface GMAccessibilityItem : UIAccessibilityElement
@property(nonatomic) int number;
@property(nonatomic, weak) UIView* view;
@end

@implementation GMAccessibilityItem

- (ac::Element)element
{
    ac::Element e;
    ac::get_element(self.number, e);
    return e;
}
- (BOOL)isAccessibilityElement { return YES; }
- (NSString*)accessibilityLabel { return apple::string(self.element.label); }
- (NSString*)accessibilityHint
{
    Element e = self.element;
    return e.hint.empty() ? nil : apple::string(e.hint);
}
- (NSString*)accessibilityValue
{
    Element e = self.element;
    if (e.role == CheckBox && e.value.empty()) return e.checked ? @"1" : @"0"; // with the toggle trait iOS reads these as on and off
    std::string v = e.value_text();
    return v.empty() ? nil : apple::string(v);
}
- (NSString*)accessibilityIdentifier { return [NSString stringWithFormat:@"gm%d", self.number]; }
- (UIAccessibilityTraits)accessibilityTraits
{
    Element e = self.element;
    UIAccessibilityTraits t = UIAccessibilityTraitNone;
    switch (e.role)
    {
        case Button: case RadioButton: case MenuItem: case Tab: t = UIAccessibilityTraitButton; break;
        case CheckBox:
            t = UIAccessibilityTraitButton;
            if (@available(iOS 17.0, *)) t = UIAccessibilityTraitToggleButton;
            break;
        case Slider: t = UIAccessibilityTraitAdjustable; break;
        case ProgressBar: t = UIAccessibilityTraitUpdatesFrequently; break;
        case Image: t = UIAccessibilityTraitImage; break;
        case Heading: t = UIAccessibilityTraitHeader; break;
        default: t = UIAccessibilityTraitStaticText; break;
    }
    if (e.selected || (e.role == RadioButton && e.checked)) t |= UIAccessibilityTraitSelected;
    if (!e.enabled) t |= UIAccessibilityTraitNotEnabled;
    return t;
}
- (CGRect)accessibilityFrame
{
    UIView* v = self.view;
    Element e = self.element;
    if (!v || !e.placed) return CGRectZero;
    CGFloat scale = v.contentScaleFactor > 0 ? v.contentScaleFactor : 1; // the game counts in pixels
    ac::Rect p = place(e, v.bounds.size.width * scale, v.bounds.size.height * scale);
    return UIAccessibilityConvertFrameToScreenCoordinates(CGRectMake(p.x / scale, p.y / scale, p.w / scale, p.h / scale), v);
}
- (void)accessibilityElementDidBecomeFocused { reader_action(self.number, Focus); }
- (BOOL)accessibilityActivate { return reader_action(self.number, Activate); }
- (void)accessibilityIncrement { reader_action(self.number, Increment); }
- (void)accessibilityDecrement { reader_action(self.number, Decrement); }
@end

namespace
{
    // All of it only on the main thread
    __weak UIView* the_view;
    NSMutableDictionary<NSNumber*, GMAccessibilityItem*>* items;
    bool sync_waits = false, focus_waits = false;
    NSMutableArray* listeners;
    NSTimer* looks;

    UIView* game_view()
    {
        UIWindow* window = nil;
        for (UIScene* scene in UIApplication.sharedApplication.connectedScenes)
        {
            if (![scene isKindOfClass:UIWindowScene.class]) continue;
            for (UIWindow* w in ((UIWindowScene*)scene).windows) if (w.isKeyWindow || !window) window = w;
        }
        if (!window && [UIApplication.sharedApplication.delegate respondsToSelector:@selector(window)]) window = UIApplication.sharedApplication.delegate.window;
        return window.rootViewController.view ? window.rootViewController.view : window;
    }

    void sync_items()
    {
        sync_waits = false;
        UIView* view = game_view();
        if (!view) return;
        if (the_view != view)
        {
            the_view.accessibilityElements = nil;
            items = nil;
        }
        if (!items) items = [NSMutableDictionary new];
        NSMutableDictionary* kept = [NSMutableDictionary new];
        NSMutableArray* all = [NSMutableArray new];
        for (int id : element_ids())
        {
            GMAccessibilityItem* it = items[@(id)];
            if (!it)
            {
                it = [[GMAccessibilityItem alloc] initWithAccessibilityContainer:view];
                it.number = id;
                it.view = view;
            }
            kept[@(id)] = it;
            [all addObject:it];
        }
        items = kept;
        the_view = view;
        view.isAccessibilityElement = NO;
        view.accessibilityElements = all.count ? all : nil;
        if (!focus_waits) UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
    }

    void ask_sync()
    {
        if (sync_waits) return;
        sync_waits = true;
        dispatch_async(dispatch_get_main_queue(), ^{ if (sync_waits) sync_items(); });
    }

    int say_to_reader(const std::string& text, bool assertive)
    {
        if (!UIAccessibilityIsVoiceOverRunning()) return NoScreenReader;
        std::string copy = text;
        apple::on_main(^{
            NSMutableDictionary* how = [@{ UIAccessibilitySpeechAttributeQueueAnnouncement : @(!assertive) } mutableCopy];
            if (@available(iOS 17.0, *)) how[UIAccessibilitySpeechAttributeAnnouncementPriority] = assertive ? UIAccessibilityPriorityHigh : UIAccessibilityPriorityDefault;
            UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, [[NSAttributedString alloc] initWithString:apple::string(copy) attributes:how]);
        });
        return Ok;
    }

    // The text size that the player chose, as a factor of the usual one (the size of body text, 17 points)
    double text_scale()
    {
        UIContentSizeCategory category = UIScreen.mainScreen.traitCollection.preferredContentSizeCategory;
        if (!category || [category isEqualToString:UIContentSizeCategoryUnspecified]) return -1;
        UITraitCollection* traits = [UITraitCollection traitCollectionWithPreferredContentSizeCategory:category];
        return [UIFont preferredFontForTextStyle:UIFontTextStyleBody compatibleWithTraitCollection:traits].pointSize / 17.0;
    }
}

namespace ac::platform
{
    const char* name() { return "iOS"; }
    void start() {}

    void stop()
    {
        apple::speech_end();
        apple::on_main(^{
            the_view.accessibilityElements = nil;
            items = nil;
        });
    }

    int reader(std::string& name)
    {
        if (!UIAccessibilityIsVoiceOverRunning()) return Off;
        name = "VoiceOver";
        return On;
    }

    int announce(const std::string& text, bool assertive) { return say_to_reader(text, assertive); }
    int announce_stop() { return say_to_reader(" ", true); }

    Settings settings()
    {
        Settings s;
        s.reduce_motion = UIAccessibilityIsReduceMotionEnabled();
        s.high_contrast = UIAccessibilityDarkerSystemColorsEnabled();
        s.reduce_transparency = UIAccessibilityIsReduceTransparencyEnabled();
        s.invert_colors = UIAccessibilityIsInvertColorsEnabled();
        s.color_help = UIAccessibilityShouldDifferentiateWithoutColor() || UIAccessibilityIsGrayscaleEnabled();
        s.bold_text = UIAccessibilityIsBoldTextEnabled();
        s.captions = UIAccessibilityIsClosedCaptioningEnabled();
        s.mono_audio = UIAccessibilityIsMonoAudioEnabled();
        s.dark_mode = UIScreen.mainScreen.traitCollection.userInterfaceStyle == UIUserInterfaceStyleDark;
        s.text_scale = text_scale();
        return s;
    }

    void watch(bool on)
    {
        apple::on_main(^{
            for (id l in listeners) [NSNotificationCenter.defaultCenter removeObserver:l];
            listeners = nil;
            [looks invalidate];
            looks = nil;
            if (!on) return;
            // dark mode has no notification
            looks = [NSTimer scheduledTimerWithTimeInterval:1 repeats:YES block:^(NSTimer*) { settings_changed(); }];
            listeners = [NSMutableArray new];
            for (NSNotificationName n in @[ UIAccessibilityVoiceOverStatusDidChangeNotification, UIAccessibilityReduceMotionStatusDidChangeNotification,
                     UIAccessibilityDarkerSystemColorsStatusDidChangeNotification, UIAccessibilityReduceTransparencyStatusDidChangeNotification,
                     UIAccessibilityInvertColorsStatusDidChangeNotification, UIAccessibilityShouldDifferentiateWithoutColorDidChangeNotification,
                     UIAccessibilityGrayscaleStatusDidChangeNotification, UIAccessibilityBoldTextStatusDidChangeNotification,
                     UIAccessibilityClosedCaptioningStatusDidChangeNotification, UIAccessibilityMonoAudioStatusDidChangeNotification,
                     UIContentSizeCategoryDidChangeNotification, UIApplicationDidBecomeActiveNotification ])
                [listeners addObject:[NSNotificationCenter.defaultCenter addObserverForName:n object:nil queue:NSOperationQueue.mainQueue
                                                                                 usingBlock:^(NSNotification*) { settings_changed(); }]];
        });
    }

    void element_changed(int id, Change what)
    {
        (void)id;
        // VoiceOver asks the elements when it needs them
        if (what == Structure) apple::on_main(^{ ask_sync(); });
    }

    void element_focused(int id)
    {
        if (id == 0) return;
        apple::on_main(^{
            if (focus_waits) return;
            focus_waits = true;
            dispatch_async(dispatch_get_main_queue(), ^{
                if (sync_waits) sync_items();
                focus_waits = false;
                GMAccessibilityItem* it = items[@(element_get_focus())];
                if (it) UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, it);
            });
        });
    }
}
