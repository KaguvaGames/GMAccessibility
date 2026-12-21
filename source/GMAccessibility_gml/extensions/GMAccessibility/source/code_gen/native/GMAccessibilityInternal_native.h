// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class AccessibilityError : std::int32_t
    {
        Ok = 0,
        Unsupported = -1,
        InvalidArgument = -2,
        NoScreenReader = -3,
        NotFound = -4,
        NoVoice = -5,
        Failed = -6
    };

    enum class AccessibilityPriority : std::int32_t
    {
        Polite = 0,
        Assertive = 1
    };

    enum class AccessibilityState : std::int32_t
    {
        Unknown = -1,
        Off = 0,
        On = 1
    };

    enum class AccessibilityRole : std::int32_t
    {
        Text = 0,
        Heading = 1,
        Button = 2,
        CheckBox = 3,
        RadioButton = 4,
        Slider = 5,
        ProgressBar = 6,
        Image = 7,
        MenuItem = 8,
        Tab = 9
    };

    enum class AccessibilityAction : std::int32_t
    {
        Focus = 0,
        Activate = 1,
        Increment = 2,
        Decrement = 3
    };

    enum class AccessibilityTtsEvent : std::int32_t
    {
        Started = 0,
        Word = 1,
        Finished = 2,
        Stopped = 3,
        Failed = 4
    };

}


namespace gm_structs
{
    struct AccessibilitySettings;
    struct AccessibilityVoice;
    struct AccessibilityVoices;

    struct AccessibilitySettings
    {
        std::int32_t screen_reader;
        std::string reader_name;
        std::int32_t reduce_motion;
        std::int32_t high_contrast;
        std::int32_t reduce_transparency;
        std::int32_t invert_colors;
        std::int32_t color_help;
        std::int32_t bold_text;
        std::int32_t captions;
        std::int32_t mono_audio;
        std::int32_t dark_mode;
        double text_scale;
        bool simulated;
    };

    struct AccessibilityVoice
    {
        std::string id;
        std::string name;
        std::string language;
        bool is_default;
        bool online;
    };

    struct AccessibilityVoices
    {
        bool success;
        std::vector<gm_structs::AccessibilityVoice> voices;
    };

}

namespace gm::wire::codec
{
    template<>
    inline void writeValue<gm_structs::AccessibilitySettings>(gm::byteio::IByteWriter& _buf, const gm_structs::AccessibilitySettings& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.screen_reader);
        gm::wire::codec::writeValue(_buf, obj.reader_name);
        gm::wire::codec::writeValue(_buf, obj.reduce_motion);
        gm::wire::codec::writeValue(_buf, obj.high_contrast);
        gm::wire::codec::writeValue(_buf, obj.reduce_transparency);
        gm::wire::codec::writeValue(_buf, obj.invert_colors);
        gm::wire::codec::writeValue(_buf, obj.color_help);
        gm::wire::codec::writeValue(_buf, obj.bold_text);
        gm::wire::codec::writeValue(_buf, obj.captions);
        gm::wire::codec::writeValue(_buf, obj.mono_audio);
        gm::wire::codec::writeValue(_buf, obj.dark_mode);
        gm::wire::codec::writeValue(_buf, obj.text_scale);
        gm::wire::codec::writeValue(_buf, obj.simulated);
    }

    template<>
    inline gm_structs::AccessibilitySettings readValue<gm_structs::AccessibilitySettings>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AccessibilitySettings obj;
        obj.screen_reader = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.reader_name = gm::wire::codec::readValue<std::string>(_buf);
        obj.reduce_motion = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.high_contrast = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.reduce_transparency = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.invert_colors = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.color_help = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.bold_text = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.captions = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.mono_audio = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.dark_mode = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.text_scale = gm::wire::codec::readValue<double>(_buf);
        obj.simulated = gm::wire::codec::readValue<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AccessibilityVoice>(gm::byteio::IByteWriter& _buf, const gm_structs::AccessibilityVoice& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.id);
        gm::wire::codec::writeValue(_buf, obj.name);
        gm::wire::codec::writeValue(_buf, obj.language);
        gm::wire::codec::writeValue(_buf, obj.is_default);
        gm::wire::codec::writeValue(_buf, obj.online);
    }

    template<>
    inline gm_structs::AccessibilityVoice readValue<gm_structs::AccessibilityVoice>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AccessibilityVoice obj;
        obj.id = gm::wire::codec::readValue<std::string>(_buf);
        obj.name = gm::wire::codec::readValue<std::string>(_buf);
        obj.language = gm::wire::codec::readValue<std::string>(_buf);
        obj.is_default = gm::wire::codec::readValue<bool>(_buf);
        obj.online = gm::wire::codec::readValue<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::AccessibilityVoices>(gm::byteio::IByteWriter& _buf, const gm_structs::AccessibilityVoices& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.success);
        gm::wire::codec::writeValue(_buf, obj.voices);
    }

    template<>
    inline gm_structs::AccessibilityVoices readValue<gm_structs::AccessibilityVoices>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::AccessibilityVoices obj;
        obj.success = gm::wire::codec::readValue<bool>(_buf);
        obj.voices = gm::wire::codec::readVector<gm_structs::AccessibilityVoice>(_buf);
        return obj;
    }

}

namespace gm::wire::details
{
    template<>
    struct gm_struct_traits<gm_structs::AccessibilitySettings>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 0;
    };

    template<>
    struct gm_struct_traits<gm_structs::AccessibilityVoice>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 1;
    };

    template<>
    struct gm_struct_traits<gm_structs::AccessibilityVoices>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 2;
    };

}

std::string accessibility_get_version();
void accessibility_shutdown();
bool accessibility_screen_reader_active();
std::string accessibility_screen_reader_name();
std::int32_t accessibility_announce(std::string_view text, std::int32_t priority);
std::int32_t accessibility_announce_stop();
std::int32_t accessibility_say(std::string_view text, bool interrupt);
gm_structs::AccessibilitySettings accessibility_get_settings();
std::int32_t accessibility_settings_listen(const gm::wire::GMFunction& callback);
void accessibility_settings_unlisten();
std::int32_t accessibility_simulate_setting(std::string_view name, double value);
void accessibility_simulate_clear();
std::int32_t accessibility_tts_get_voices(const gm::wire::GMFunction& callback);
std::int32_t accessibility_tts_speak(std::string_view text, bool interrupt, const std::optional<gm::wire::GMFunction>& callback);
std::int32_t accessibility_tts_stop();
std::int32_t accessibility_tts_pause();
std::int32_t accessibility_tts_resume();
bool accessibility_tts_is_speaking();
std::int32_t accessibility_tts_set_voice(std::string_view id);
std::int32_t accessibility_tts_set_rate(double rate);
std::int32_t accessibility_tts_set_pitch(double pitch);
std::int32_t accessibility_tts_set_volume(double volume);
std::int32_t accessibility_element_add(std::int32_t role, std::string_view label);
std::int32_t accessibility_element_remove(std::int32_t element);
void accessibility_element_clear();
bool accessibility_element_exists(std::int32_t element);
std::int32_t accessibility_element_count();
std::int32_t accessibility_element_set_space(double width, double height, bool keep_aspect);
std::int32_t accessibility_element_set_rect(std::int32_t element, double x, double y, double width, double height);
std::int32_t accessibility_element_set_label(std::int32_t element, std::string_view label);
std::int32_t accessibility_element_set_hint(std::int32_t element, std::string_view hint);
std::int32_t accessibility_element_set_value(std::int32_t element, std::string_view value);
std::int32_t accessibility_element_set_range(std::int32_t element, double now, double minimum, double maximum);
std::int32_t accessibility_element_set_enabled(std::int32_t element, bool enabled);
std::int32_t accessibility_element_set_checked(std::int32_t element, bool checked);
std::int32_t accessibility_element_set_selected(std::int32_t element, bool selected);
std::int32_t accessibility_element_focus(std::int32_t element);
std::int32_t accessibility_element_get_focus();
std::int32_t accessibility_element_listen(const gm::wire::GMFunction& callback);
void accessibility_element_unlisten();
std::int32_t accessibility_element_simulate(std::int32_t element, std::int32_t action);
