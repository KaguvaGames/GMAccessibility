// The functions that GameMaker calls (Windows, macOS, Linux, iOS). Everything happens in core/ac_core.cpp and platform/*.
#include "GMAccessibility_native.h"
#include "../core/ac_core.h"

using gm::wire::GMFunction;

namespace
{
    gm_structs::AccessibilitySettings convert(const ac::Settings& s)
    {
        return { s.screen_reader, s.reader_name, s.reduce_motion, s.high_contrast, s.reduce_transparency, s.invert_colors, s.color_help,
            s.bold_text, s.captions, s.mono_audio, s.dark_mode, s.text_scale, s.simulated };
    }
}

std::string accessibility_get_version() { return ac::version(); }
void accessibility_shutdown() { ac::shutdown(); }

bool accessibility_screen_reader_active() { return ac::reader_active(); }
std::string accessibility_screen_reader_name() { return ac::reader_name(); }
std::int32_t accessibility_announce(std::string_view text, std::int32_t priority) { return ac::announce(text, priority); }
std::int32_t accessibility_announce_stop() { return ac::announce_stop(); }
std::int32_t accessibility_say(std::string_view text, bool interrupt) { return ac::say(text, interrupt); }

gm_structs::AccessibilitySettings accessibility_get_settings() { return convert(ac::settings()); }
std::int32_t accessibility_settings_listen(const GMFunction& callback)
{
    return ac::settings_listen([callback](const ac::Settings& s) { callback.call(convert(s)); });
}
void accessibility_settings_unlisten() { ac::settings_unlisten(); }
std::int32_t accessibility_simulate_setting(std::string_view name, double value) { return ac::simulate_setting(name, value); }
void accessibility_simulate_clear() { ac::simulate_clear(); }

std::int32_t accessibility_tts_get_voices(const GMFunction& callback)
{
    return ac::voices([callback](bool success, const std::vector<ac::Voice>& voices)
    {
        gm_structs::AccessibilityVoices out;
        out.success = success;
        for (const auto& v : voices) out.voices.push_back({ v.id, v.name, v.language, v.is_default, v.online });
        callback.call(out);
    });
}
std::int32_t accessibility_tts_speak(std::string_view text, bool interrupt, const std::optional<GMFunction>& callback)
{
    if (!callback) return ac::speak(text, interrupt, nullptr);
    GMFunction f = *callback;
    return ac::speak(text, interrupt, [f](int event, int utterance, int position, int length)
    {
        f.call(std::int32_t(event), std::int32_t(utterance), std::int32_t(position), std::int32_t(length));
    });
}
std::int32_t accessibility_tts_stop() { return ac::speak_stop(); }
std::int32_t accessibility_tts_pause() { return ac::speak_pause(); }
std::int32_t accessibility_tts_resume() { return ac::speak_resume(); }
bool accessibility_tts_is_speaking() { return ac::speaking(); }
std::int32_t accessibility_tts_set_voice(std::string_view id) { return ac::set_voice(id); }
std::int32_t accessibility_tts_set_rate(double rate) { return ac::set_rate(rate); }
std::int32_t accessibility_tts_set_pitch(double pitch) { return ac::set_pitch(pitch); }
std::int32_t accessibility_tts_set_volume(double volume) { return ac::set_volume(volume); }

std::int32_t accessibility_element_add(std::int32_t role, std::string_view label) { return ac::element_add(role, label); }
std::int32_t accessibility_element_remove(std::int32_t element) { return ac::element_remove(element); }
void accessibility_element_clear() { ac::element_clear(); }
bool accessibility_element_exists(std::int32_t element) { return ac::element_exists(element); }
std::int32_t accessibility_element_count() { return ac::element_count(); }
std::int32_t accessibility_element_set_space(double width, double height, bool keep_aspect) { return ac::element_space(width, height, keep_aspect); }
std::int32_t accessibility_element_set_rect(std::int32_t element, double x, double y, double width, double height)
{
    return ac::element_rect(element, x, y, width, height);
}
std::int32_t accessibility_element_set_label(std::int32_t element, std::string_view label) { return ac::element_text(element, 0, label); }
std::int32_t accessibility_element_set_hint(std::int32_t element, std::string_view hint) { return ac::element_text(element, 1, hint); }
std::int32_t accessibility_element_set_value(std::int32_t element, std::string_view value) { return ac::element_text(element, 2, value); }
std::int32_t accessibility_element_set_range(std::int32_t element, double now, double minimum, double maximum)
{
    return ac::element_range(element, now, minimum, maximum);
}
std::int32_t accessibility_element_set_enabled(std::int32_t element, bool enabled) { return ac::element_flag(element, 0, enabled); }
std::int32_t accessibility_element_set_checked(std::int32_t element, bool checked) { return ac::element_flag(element, 1, checked); }
std::int32_t accessibility_element_set_selected(std::int32_t element, bool selected) { return ac::element_flag(element, 2, selected); }
std::int32_t accessibility_element_focus(std::int32_t element) { return ac::element_focus(element); }
std::int32_t accessibility_element_get_focus() { return ac::element_get_focus(); }
std::int32_t accessibility_element_listen(const GMFunction& callback)
{
    return ac::element_listen([callback](int action, int element) { callback.call(std::int32_t(action), std::int32_t(element)); });
}
void accessibility_element_unlisten() { ac::element_unlisten(); }
std::int32_t accessibility_element_simulate(std::int32_t element, std::int32_t action) { return ac::element_simulate(element, action); }
