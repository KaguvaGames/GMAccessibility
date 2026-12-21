// ##### extgen :: Auto-generated file do not edit!! #####

#include "GMAccessibilityInternal_native.h"
#include "GMAccessibilityInternal_exports.h"

using namespace gm_structs;
using namespace gm::wire::codec;

static gm::runtime::DispatchQueue __dispatch_queue;

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMAccessibility_invocation_handler(char* __ret_buffer, double __ret_buffer_length)
{
    gm::byteio::BufferWriter __bw{ __ret_buffer, static_cast<size_t>(__ret_buffer_length) };
    return __dispatch_queue.fetch(__bw);
}

GMEXPORT char* __EXT_NATIVE__accessibility_get_version()
{
    static std::string __result;
    __result = accessibility_get_version();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__accessibility_shutdown()
{
    accessibility_shutdown();
    return 0;
}

GMEXPORT double __EXT_NATIVE__accessibility_screen_reader_active()
{
    auto&& __result = accessibility_screen_reader_active();
    return static_cast<double>(__result);
}

GMEXPORT char* __EXT_NATIVE__accessibility_screen_reader_name()
{
    static std::string __result;
    __result = accessibility_screen_reader_name();
    return (char*)__result.c_str();
}

GMEXPORT double __EXT_NATIVE__accessibility_announce(char* text, double priority)
{
    auto&& __result = accessibility_announce(text, static_cast<std::int32_t>(priority));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_announce_stop()
{
    auto&& __result = accessibility_announce_stop();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_say(char* text, double interrupt)
{
    auto&& __result = accessibility_say(text, static_cast<bool>(interrupt));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_get_settings(char* __ret_buffer, double __ret_buffer_length)
{
    auto&& __result = accessibility_get_settings();
    gm::byteio::BufferWriter __bw{__ret_buffer, static_cast<size_t>(__ret_buffer_length)};

    // return: __result, type: struct AccessibilitySettings
    gm::wire::codec::writeValue(__bw, __result);
    return 0;
}

GMEXPORT double __EXT_NATIVE__accessibility_settings_listen(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = accessibility_settings_listen(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_settings_unlisten()
{
    accessibility_settings_unlisten();
    return 0;
}

GMEXPORT double __EXT_NATIVE__accessibility_simulate_setting(char* name, double value)
{
    auto&& __result = accessibility_simulate_setting(name, static_cast<double>(value));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_simulate_clear()
{
    accessibility_simulate_clear();
    return 0;
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_get_voices(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = accessibility_tts_get_voices(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_speak(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: text, type: String
    std::string_view text = gm::wire::codec::readValue<std::string_view>(__br);

    // field: interrupt, type: Bool
    bool interrupt = gm::wire::codec::readValue<bool>(__br);

    // field: callback, type: optional<Function>
    std::optional<gm::wire::GMFunction> callback = std::nullopt;
    if (gm::wire::codec::readValue<bool>(__br))
    {
        callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);
    }

    auto&& __result = accessibility_tts_speak(text, interrupt, callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_stop()
{
    auto&& __result = accessibility_tts_stop();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_pause()
{
    auto&& __result = accessibility_tts_pause();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_resume()
{
    auto&& __result = accessibility_tts_resume();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_is_speaking()
{
    auto&& __result = accessibility_tts_is_speaking();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_set_voice(char* id)
{
    auto&& __result = accessibility_tts_set_voice(id);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_set_rate(double rate)
{
    auto&& __result = accessibility_tts_set_rate(static_cast<double>(rate));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_set_pitch(double pitch)
{
    auto&& __result = accessibility_tts_set_pitch(static_cast<double>(pitch));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_tts_set_volume(double volume)
{
    auto&& __result = accessibility_tts_set_volume(static_cast<double>(volume));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_add(double role, char* label)
{
    auto&& __result = accessibility_element_add(static_cast<std::int32_t>(role), label);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_remove(double element)
{
    auto&& __result = accessibility_element_remove(static_cast<std::int32_t>(element));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_clear()
{
    accessibility_element_clear();
    return 0;
}

GMEXPORT double __EXT_NATIVE__accessibility_element_exists(double element)
{
    auto&& __result = accessibility_element_exists(static_cast<std::int32_t>(element));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_count()
{
    auto&& __result = accessibility_element_count();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_space(double width, double height, double keep_aspect)
{
    auto&& __result = accessibility_element_set_space(static_cast<double>(width), static_cast<double>(height), static_cast<bool>(keep_aspect));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_rect(double element, double x, double y, double width, double height)
{
    auto&& __result = accessibility_element_set_rect(static_cast<std::int32_t>(element), static_cast<double>(x), static_cast<double>(y), static_cast<double>(width), static_cast<double>(height));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_label(double element, char* label)
{
    auto&& __result = accessibility_element_set_label(static_cast<std::int32_t>(element), label);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_hint(double element, char* hint)
{
    auto&& __result = accessibility_element_set_hint(static_cast<std::int32_t>(element), hint);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_value(double element, char* value)
{
    auto&& __result = accessibility_element_set_value(static_cast<std::int32_t>(element), value);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_range(double element, double now, double minimum, double maximum)
{
    auto&& __result = accessibility_element_set_range(static_cast<std::int32_t>(element), static_cast<double>(now), static_cast<double>(minimum), static_cast<double>(maximum));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_enabled(double element, double enabled)
{
    auto&& __result = accessibility_element_set_enabled(static_cast<std::int32_t>(element), static_cast<bool>(enabled));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_checked(double element, double checked)
{
    auto&& __result = accessibility_element_set_checked(static_cast<std::int32_t>(element), static_cast<bool>(checked));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_set_selected(double element, double selected)
{
    auto&& __result = accessibility_element_set_selected(static_cast<std::int32_t>(element), static_cast<bool>(selected));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_focus(double element)
{
    auto&& __result = accessibility_element_focus(static_cast<std::int32_t>(element));
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_get_focus()
{
    auto&& __result = accessibility_element_get_focus();
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_listen(char* __arg_buffer, double __arg_buffer_length)
{
    gm::byteio::BufferReader __br{__arg_buffer, static_cast<size_t>(__arg_buffer_length)};

    // field: callback, type: Function
    gm::wire::GMFunction callback = gm::wire::codec::readFunction(__br, &__dispatch_queue);

    auto&& __result = accessibility_element_listen(callback);
    return static_cast<double>(__result);
}

GMEXPORT double __EXT_NATIVE__accessibility_element_unlisten()
{
    accessibility_element_unlisten();
    return 0;
}

GMEXPORT double __EXT_NATIVE__accessibility_element_simulate(double element, double action)
{
    auto&& __result = accessibility_element_simulate(static_cast<std::int32_t>(element), static_cast<std::int32_t>(action));
    return static_cast<double>(__result);
}

