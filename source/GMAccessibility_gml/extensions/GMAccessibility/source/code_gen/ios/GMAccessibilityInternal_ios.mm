// ##### extgen :: Auto-generated file do not edit!! #####

#import "GMAccessibilityInternal_ios.h"
#import "native/GMAccessibilityInternal_exports.h"
#import <objc/runtime.h>


extern "C" const char* extOptGetString(char* _ext, char* _opt);

// Adapter: matches const signature expected by the C++ API
static const char* ExtOptGetString(const char* ext, const char* opt)
{
    return extOptGetString(const_cast<char*>(ext), const_cast<char*>(opt));
}

static BOOL GMIsSubclassOf(Class cls, Class base)
{
    for (Class c = cls; c != Nil; c = class_getSuperclass(c)) {
        if (c == base) return YES;
    }
    return NO;
}

static void GMInjectSelectorsIntoSubclass(Class subclass, Class base)
{
    // Build set of methods already defined on subclass
    unsigned subCount = 0;
    Method *subList = class_copyMethodList(subclass, &subCount);

    CFMutableSetRef owned = CFSetCreateMutable(kCFAllocatorDefault, 0, NULL);
    for (unsigned i = 0; i < subCount; ++i) {
        CFSetAddValue(owned, method_getName(subList[i]));
    }

    // Walk base class methods
    unsigned baseCount = 0;
    Method *baseList = class_copyMethodList(base, &baseCount);

    for (unsigned i = 0; i < baseCount; ++i) {
        SEL sel = method_getName(baseList[i]);
        const char *name = sel_getName(sel);

        // Only inject extension selectors (methods prefixed with __EXT_NATIVE__)
        if (!name || strncmp(name, "__EXT_NATIVE__", 13) != 0) continue;

        // Add only if subclass doesn't already have it
        if (!CFSetContainsValue(owned, sel)) {
            IMP imp = method_getImplementation(baseList[i]);
            const char *types = method_getTypeEncoding(baseList[i]);
            if (class_addMethod(subclass, sel, imp, types)) {
                CFSetAddValue(owned, sel);
            }
        }
    }

    if (subList) free(subList);
    if (baseList) free(baseList);
    if (owned) CFRelease(owned);
}

@implementation GMAccessibilityInternal

+ (void)load
{
    // Find all loaded classes
    int num = objc_getClassList(NULL, 0);
    if (num <= 0) return;

    Class *classes = (Class *)malloc(sizeof(Class) * (unsigned)num);
    num = objc_getClassList(classes, num);

    Class base = [GMAccessibilityInternal class];

    for (int i = 0; i < num; ++i) {
        Class cls = classes[i];
        if (cls == base) continue;

        // We only care about direct or indirect subclasses
        if (GMIsSubclassOf(cls, base)) {
            GMInjectSelectorsIntoSubclass(cls, base);
        }
    }

    free(classes);

    gm::details::GMRTRunnerInterface ri{};
    ri.ExtOptGetString = &ExtOptGetString;
    GMExtensionInitialise(&ri, sizeof(ri));
}

- (char*)__EXT_NATIVE__accessibility_get_version
{
    return __EXT_NATIVE__accessibility_get_version();
}
- (double)__EXT_NATIVE__accessibility_shutdown
{
    return __EXT_NATIVE__accessibility_shutdown();
}
- (double)__EXT_NATIVE__accessibility_screen_reader_active
{
    return __EXT_NATIVE__accessibility_screen_reader_active();
}
- (char*)__EXT_NATIVE__accessibility_screen_reader_name
{
    return __EXT_NATIVE__accessibility_screen_reader_name();
}
- (double)__EXT_NATIVE__accessibility_announce:(char*)text arg1:(double)priority
{
    return __EXT_NATIVE__accessibility_announce(text, priority);
}
- (double)__EXT_NATIVE__accessibility_announce_stop
{
    return __EXT_NATIVE__accessibility_announce_stop();
}
- (double)__EXT_NATIVE__accessibility_say:(char*)text arg1:(double)interrupt
{
    return __EXT_NATIVE__accessibility_say(text, interrupt);
}
- (double)__EXT_NATIVE__accessibility_get_settings:(char*)__ret_buffer arg1:(double)__ret_buffer_length
{
    return __EXT_NATIVE__accessibility_get_settings(__ret_buffer, __ret_buffer_length);
}
- (double)__EXT_NATIVE__accessibility_settings_listen:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__accessibility_settings_listen(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__accessibility_settings_unlisten
{
    return __EXT_NATIVE__accessibility_settings_unlisten();
}
- (double)__EXT_NATIVE__accessibility_simulate_setting:(char*)name arg1:(double)value
{
    return __EXT_NATIVE__accessibility_simulate_setting(name, value);
}
- (double)__EXT_NATIVE__accessibility_simulate_clear
{
    return __EXT_NATIVE__accessibility_simulate_clear();
}
- (double)__EXT_NATIVE__accessibility_tts_get_voices:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__accessibility_tts_get_voices(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__accessibility_tts_speak:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__accessibility_tts_speak(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__accessibility_tts_stop
{
    return __EXT_NATIVE__accessibility_tts_stop();
}
- (double)__EXT_NATIVE__accessibility_tts_pause
{
    return __EXT_NATIVE__accessibility_tts_pause();
}
- (double)__EXT_NATIVE__accessibility_tts_resume
{
    return __EXT_NATIVE__accessibility_tts_resume();
}
- (double)__EXT_NATIVE__accessibility_tts_is_speaking
{
    return __EXT_NATIVE__accessibility_tts_is_speaking();
}
- (double)__EXT_NATIVE__accessibility_tts_set_voice:(char*)id
{
    return __EXT_NATIVE__accessibility_tts_set_voice(id);
}
- (double)__EXT_NATIVE__accessibility_tts_set_rate:(double)rate
{
    return __EXT_NATIVE__accessibility_tts_set_rate(rate);
}
- (double)__EXT_NATIVE__accessibility_tts_set_pitch:(double)pitch
{
    return __EXT_NATIVE__accessibility_tts_set_pitch(pitch);
}
- (double)__EXT_NATIVE__accessibility_tts_set_volume:(double)volume
{
    return __EXT_NATIVE__accessibility_tts_set_volume(volume);
}
- (double)__EXT_NATIVE__accessibility_element_add:(double)role arg1:(char*)label
{
    return __EXT_NATIVE__accessibility_element_add(role, label);
}
- (double)__EXT_NATIVE__accessibility_element_remove:(double)element
{
    return __EXT_NATIVE__accessibility_element_remove(element);
}
- (double)__EXT_NATIVE__accessibility_element_clear
{
    return __EXT_NATIVE__accessibility_element_clear();
}
- (double)__EXT_NATIVE__accessibility_element_exists:(double)element
{
    return __EXT_NATIVE__accessibility_element_exists(element);
}
- (double)__EXT_NATIVE__accessibility_element_count
{
    return __EXT_NATIVE__accessibility_element_count();
}
- (double)__EXT_NATIVE__accessibility_element_set_space:(double)width arg1:(double)height arg2:(double)keep_aspect
{
    return __EXT_NATIVE__accessibility_element_set_space(width, height, keep_aspect);
}
- (double)__EXT_NATIVE__accessibility_element_set_rect:(double)element arg1:(double)x arg2:(double)y arg3:(double)width arg4:(double)height
{
    return __EXT_NATIVE__accessibility_element_set_rect(element, x, y, width, height);
}
- (double)__EXT_NATIVE__accessibility_element_set_label:(double)element arg1:(char*)label
{
    return __EXT_NATIVE__accessibility_element_set_label(element, label);
}
- (double)__EXT_NATIVE__accessibility_element_set_hint:(double)element arg1:(char*)hint
{
    return __EXT_NATIVE__accessibility_element_set_hint(element, hint);
}
- (double)__EXT_NATIVE__accessibility_element_set_value:(double)element arg1:(char*)value
{
    return __EXT_NATIVE__accessibility_element_set_value(element, value);
}
- (double)__EXT_NATIVE__accessibility_element_set_range:(double)element arg1:(double)now arg2:(double)minimum arg3:(double)maximum
{
    return __EXT_NATIVE__accessibility_element_set_range(element, now, minimum, maximum);
}
- (double)__EXT_NATIVE__accessibility_element_set_enabled:(double)element arg1:(double)enabled
{
    return __EXT_NATIVE__accessibility_element_set_enabled(element, enabled);
}
- (double)__EXT_NATIVE__accessibility_element_set_checked:(double)element arg1:(double)checked
{
    return __EXT_NATIVE__accessibility_element_set_checked(element, checked);
}
- (double)__EXT_NATIVE__accessibility_element_set_selected:(double)element arg1:(double)selected
{
    return __EXT_NATIVE__accessibility_element_set_selected(element, selected);
}
- (double)__EXT_NATIVE__accessibility_element_focus:(double)element
{
    return __EXT_NATIVE__accessibility_element_focus(element);
}
- (double)__EXT_NATIVE__accessibility_element_get_focus
{
    return __EXT_NATIVE__accessibility_element_get_focus();
}
- (double)__EXT_NATIVE__accessibility_element_listen:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__accessibility_element_listen(__arg_buffer, __arg_buffer_length);
}
- (double)__EXT_NATIVE__accessibility_element_unlisten
{
    return __EXT_NATIVE__accessibility_element_unlisten();
}
- (double)__EXT_NATIVE__accessibility_element_simulate:(double)element arg1:(double)action
{
    return __EXT_NATIVE__accessibility_element_simulate(element, action);
}
- (double)__EXT_NATIVE__GMAccessibility_invocation_handler:(char*)__arg_buffer arg1:(double)__arg_buffer_length
{
    return __EXT_NATIVE__GMAccessibility_invocation_handler(__arg_buffer, __arg_buffer_length);
}
@end

