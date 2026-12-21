// macOS: VoiceOver through NSAccessibility. The elements are children of the view that the game draws in
#import <objc/runtime.h>
#import <Cocoa/Cocoa.h>
#import <MediaAccessibility/MediaAccessibility.h>

#include <map>

#include "ac_apple.h"

using namespace ac;

@interface GMAccessibilityItem : NSAccessibilityElement
@property(nonatomic) int number;
@property(nonatomic, weak) NSView* view;
@end

@implementation GMAccessibilityItem

- (ac::Element)element
{
    ac::Element e;
    ac::get_element(self.number, e);
    return e;
}

- (NSAccessibilityRole)accessibilityRole
{
    switch (self.element.role)
    {
        case Button: return NSAccessibilityButtonRole;
        case CheckBox: return NSAccessibilityCheckBoxRole;
        case RadioButton: return NSAccessibilityRadioButtonRole;
        case Slider: return NSAccessibilitySliderRole;
        case ProgressBar: return NSAccessibilityProgressIndicatorRole;
        case Image: return NSAccessibilityImageRole;
        case MenuItem: return NSAccessibilityButtonRole; // a menu item outside a menu confuses VoiceOver
        case Tab: return NSAccessibilityRadioButtonRole;
        case Heading: return @"AXHeading";
        default: return NSAccessibilityStaticTextRole;
    }
}
- (NSAccessibilitySubrole)accessibilitySubrole { return self.element.role == Tab ? NSAccessibilityTabButtonSubrole : nil; }
- (NSString*)accessibilityRoleDescription { return NSAccessibilityRoleDescription(self.accessibilityRole, self.accessibilitySubrole); }

- (BOOL)isAccessibilityElement { return YES; }
- (NSString*)accessibilityLabel
{
    Element e = self.element;
    return e.role == ac::Text ? nil : apple::string(e.label); // static text is read from its value
}
- (NSString*)accessibilityHelp
{
    Element e = self.element;
    return e.hint.empty() ? nil : apple::string(e.hint);
}
- (id)accessibilityValue
{
    Element e = self.element;
    if (e.role == ac::Text) return apple::string(e.value.empty() ? e.label : e.label + ", " + e.value);
    if (e.role == CheckBox || e.role == RadioButton) return @(e.checked);
    if (e.role == Tab) return @(e.selected);
    if (e.ranged && e.value.empty()) return @(e.now);
    if (e.role == Heading) return @1;
    return e.value.empty() ? nil : apple::string(e.value);
}
- (NSString*)accessibilityValueDescription
{
    Element e = self.element;
    return e.value.empty() ? nil : apple::string(e.value);
}
- (id)accessibilityMinValue { Element e = self.element; return e.ranged ? @(e.minimum) : nil; }
- (id)accessibilityMaxValue { Element e = self.element; return e.ranged ? @(e.maximum) : nil; }
- (BOOL)isAccessibilityEnabled { return self.element.enabled; }
- (BOOL)isAccessibilitySelected { Element e = self.element; return e.selected || (e.role == RadioButton && e.checked); }
- (NSString*)accessibilityIdentifier { return [NSString stringWithFormat:@"gm%d", self.number]; }
- (id)accessibilityParent { return self.view; }
- (id)accessibilityWindow { return self.view.window; }
- (id)accessibilityTopLevelUIElement { return self.view.window; }

- (NSRect)accessibilityFrame
{
    NSView* v = self.view;
    Element e = self.element;
    if (!v.window || !e.placed) return NSZeroRect;
    // the game counts in the window's pixels, from the top left
    NSSize pixels = [v convertRectToBacking:v.bounds].size;
    ac::Rect p = place(e, pixels.width, pixels.height);
    CGFloat scale = pixels.width > 0 ? v.bounds.size.width / pixels.width : 1;
    NSRect r = NSMakeRect(p.x * scale, p.y * scale, p.w * scale, p.h * scale);
    if (!v.isFlipped) r.origin.y = v.bounds.size.height - r.origin.y - r.size.height;
    return [v.window convertRectToScreen:[v convertRect:r toView:nil]];
}

- (BOOL)isAccessibilityFocused { return element_get_focus() == self.number; }
- (void)setAccessibilityFocused:(BOOL)focused
{
    if (!focused || element_get_focus() == self.number) return;
    if (reader_action(self.number, Focus)) platform::element_focused(self.number);
}
- (BOOL)accessibilityPerformPress { return reader_action(self.number, Activate); }
- (BOOL)accessibilityPerformIncrement { return reader_action(self.number, Increment); }
- (BOOL)accessibilityPerformDecrement { return reader_action(self.number, Decrement); }
- (BOOL)isAccessibilitySelectorAllowed:(SEL)selector
{
    Element e = self.element;
    if (selector == @selector(accessibilityPerformPress)) return e.enabled && e.can_activate();
    if (selector == @selector(accessibilityPerformIncrement) || selector == @selector(accessibilityPerformDecrement)) return e.enabled && e.role == Slider;
    if (selector == @selector(accessibilitySubrole)) return e.role == Tab;
    if (selector == @selector(accessibilityMinValue) || selector == @selector(accessibilityMaxValue)) return e.ranged;
    return [super isAccessibilitySelectorAllowed:selector];
}
@end

namespace
{
    // All of it only on the main thread
    __weak NSView* the_view;
    NSMutableDictionary<NSNumber*, GMAccessibilityItem*>* items;
    bool sync_waits = false, focus_waits = false;
    NSTimer* watcher;
    id display_listener;

    NSWindow* game_window()
    {
        NSWindow* w = NSApp.mainWindow ? NSApp.mainWindow : NSApp.keyWindow;
        if (w.contentView) return w;
        for (NSWindow* each in NSApp.windows) if (each.visible && each.contentView) return each;
        return nil;
    }

    // macOS asks the program for the thing with the focus, that asks the window, and that asks the view that gets the keys. The view must name our element
    id focused_item(id view)
    {
        GMAccessibilityItem* it = the_view && [view window] == the_view.window ? items[@(element_get_focus())] : nil;
        return it ? it : view;
    }

    void teach_focus(NSView* view)
    {
        Class c = [view.window.firstResponder class];
        if (![c isSubclassOfClass:NSView.class] || c == NSView.class) return; // only the game's own kind of view
        class_replaceMethod(c, @selector(accessibilityFocusedUIElement), imp_implementationWithBlock(^id(id me) { return focused_item(me); }), "@@:");
    }

    // Gives the view the list of elements again
    void sync_items()
    {
        sync_waits = false;
        NSView* view = game_window().contentView;
        if (!view) return;
        if (the_view != view) items = nil;
        if (!items) items = [NSMutableDictionary new];
        NSMutableDictionary* kept = [NSMutableDictionary new];
        NSMutableArray* children = [NSMutableArray new];
        for (int id : element_ids())
        {
            GMAccessibilityItem* it = items[@(id)];
            if (!it)
            {
                it = [GMAccessibilityItem new];
                it.number = id;
                it.view = view;
            }
            kept[@(id)] = it;
            [children addObject:it];
        }
        for (NSNumber* key in items)
            if (!kept[key]) NSAccessibilityPostNotification(items[key], NSAccessibilityUIElementDestroyedNotification);
        items = kept;
        if (the_view != view) teach_focus(view);
        the_view = view;
        view.accessibilityElement = YES;
        view.accessibilityRole = NSAccessibilityGroupRole;
        view.accessibilityLabel = children.count ? view.window.title : nil;
        view.accessibilityChildren = children;
        NSAccessibilityPostNotification(view, NSAccessibilityLayoutChangedNotification);
    }

    void ask_sync()
    {
        if (sync_waits) return;
        sync_waits = true;
        dispatch_async(dispatch_get_main_queue(), ^{ if (sync_waits) sync_items(); });
    }

    int say_to_reader(const std::string& text, bool assertive)
    {
        if (!NSWorkspace.sharedWorkspace.voiceOverEnabled) return NoScreenReader;
        std::string copy = text;
        apple::on_main(^{
            // VoiceOver only listens to an element of the active program
            NSWindow* w = game_window();
            id from = w ? (id)w : (id)NSApp;
            NSAccessibilityPostNotificationWithUserInfo(from, NSAccessibilityAnnouncementRequestedNotification, @{
                NSAccessibilityAnnouncementKey : apple::string(copy),
                NSAccessibilityPriorityKey : @(assertive ? NSAccessibilityPriorityHigh : NSAccessibilityPriorityMedium)
            });
        });
        return Ok;
    }
}

namespace ac::platform
{
    const char* name() { return "macOS"; }
    void start() {}

    void stop()
    {
        apple::speech_end();
        apple::on_main(^{
            the_view.accessibilityChildren = nil;
            items = nil;
        });
    }

    int reader(std::string& name)
    {
        if (!NSWorkspace.sharedWorkspace.voiceOverEnabled) return Off;
        name = "VoiceOver";
        return On;
    }

    int announce(const std::string& text, bool assertive) { return say_to_reader(text, assertive); }
    int announce_stop() { return say_to_reader(" ", true); }

    Settings settings()
    {
        Settings s;
        NSWorkspace* w = NSWorkspace.sharedWorkspace;
        s.reduce_motion = w.accessibilityDisplayShouldReduceMotion;
        s.high_contrast = w.accessibilityDisplayShouldIncreaseContrast;
        s.reduce_transparency = w.accessibilityDisplayShouldReduceTransparency;
        s.invert_colors = w.accessibilityDisplayShouldInvertColors;
        s.color_help = w.accessibilityDisplayShouldDifferentiateWithoutColor;
        s.captions = MACaptionAppearanceGetDisplayType(kMACaptionAppearanceDomainUser) == kMACaptionAppearanceDisplayTypeAlwaysOn;
        s.dark_mode = [[NSUserDefaults.standardUserDefaults stringForKey:@"AppleInterfaceStyle"] isEqualToString:@"Dark"];
        return s;
    }

    void watch(bool on)
    {
        apple::on_main(^{
            [watcher invalidate];
            watcher = nil;
            NSNotificationCenter* center = NSWorkspace.sharedWorkspace.notificationCenter;
            if (display_listener) [center removeObserver:display_listener];
            display_listener = nil;
            if (!on) return;
            display_listener = [center addObserverForName:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification object:nil queue:NSOperationQueue.mainQueue
                                               usingBlock:^(NSNotification*) { settings_changed(); }];
            // VoiceOver, captions and dark mode have no common notification
            watcher = [NSTimer timerWithTimeInterval:1 repeats:YES block:^(NSTimer*) { settings_changed(); }];
            [NSRunLoop.mainRunLoop addTimer:watcher forMode:NSRunLoopCommonModes];
        });
    }

    void element_changed(int id, Change what)
    {
        apple::on_main(^{
            if (what == Structure) { ask_sync(); return; }
            GMAccessibilityItem* it = items[@(id)];
            if (!it || what == Place) return;
            if (what == Label) NSAccessibilityPostNotification(it, NSAccessibilityTitleChangedNotification);
            else NSAccessibilityPostNotification(it, NSAccessibilityValueChangedNotification);
        });
    }

    void element_focused(int id)
    {
        if (id == 0) return;
        apple::on_main(^{
            if (focus_waits) return;
            focus_waits = true;
            dispatch_async(dispatch_get_main_queue(), ^{
                focus_waits = false;
                if (sync_waits) sync_items();
                GMAccessibilityItem* it = items[@(element_get_focus())];
                if (it) NSAccessibilityPostNotification(it, NSAccessibilityFocusedUIElementChangedNotification);
            });
        });
    }
}
