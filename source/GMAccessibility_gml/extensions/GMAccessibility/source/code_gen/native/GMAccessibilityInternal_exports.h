// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include "core/GMExtUtils.h"

// Internal function used for fetching dispatched function calls to GML
GMEXPORT double __EXT_NATIVE__GMAccessibility_invocation_handler(char* __ret_buffer, double __ret_buffer_length);

GMEXPORT char* __EXT_NATIVE__accessibility_get_version();
GMEXPORT double __EXT_NATIVE__accessibility_shutdown();
GMEXPORT double __EXT_NATIVE__accessibility_screen_reader_active();
GMEXPORT char* __EXT_NATIVE__accessibility_screen_reader_name();
GMEXPORT double __EXT_NATIVE__accessibility_announce(char* text, double priority);
GMEXPORT double __EXT_NATIVE__accessibility_announce_stop();
GMEXPORT double __EXT_NATIVE__accessibility_say(char* text, double interrupt);
GMEXPORT double __EXT_NATIVE__accessibility_get_settings(char* __ret_buffer, double __ret_buffer_length);
GMEXPORT double __EXT_NATIVE__accessibility_settings_listen(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__accessibility_settings_unlisten();
GMEXPORT double __EXT_NATIVE__accessibility_simulate_setting(char* name, double value);
GMEXPORT double __EXT_NATIVE__accessibility_simulate_clear();
GMEXPORT double __EXT_NATIVE__accessibility_tts_get_voices(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__accessibility_tts_speak(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__accessibility_tts_stop();
GMEXPORT double __EXT_NATIVE__accessibility_tts_pause();
GMEXPORT double __EXT_NATIVE__accessibility_tts_resume();
GMEXPORT double __EXT_NATIVE__accessibility_tts_is_speaking();
GMEXPORT double __EXT_NATIVE__accessibility_tts_set_voice(char* id);
GMEXPORT double __EXT_NATIVE__accessibility_tts_set_rate(double rate);
GMEXPORT double __EXT_NATIVE__accessibility_tts_set_pitch(double pitch);
GMEXPORT double __EXT_NATIVE__accessibility_tts_set_volume(double volume);
GMEXPORT double __EXT_NATIVE__accessibility_element_add(double role, char* label);
GMEXPORT double __EXT_NATIVE__accessibility_element_remove(double element);
GMEXPORT double __EXT_NATIVE__accessibility_element_clear();
GMEXPORT double __EXT_NATIVE__accessibility_element_exists(double element);
GMEXPORT double __EXT_NATIVE__accessibility_element_count();
GMEXPORT double __EXT_NATIVE__accessibility_element_set_space(double width, double height, double keep_aspect);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_rect(double element, double x, double y, double width, double height);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_label(double element, char* label);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_hint(double element, char* hint);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_value(double element, char* value);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_range(double element, double now, double minimum, double maximum);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_enabled(double element, double enabled);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_checked(double element, double checked);
GMEXPORT double __EXT_NATIVE__accessibility_element_set_selected(double element, double selected);
GMEXPORT double __EXT_NATIVE__accessibility_element_focus(double element);
GMEXPORT double __EXT_NATIVE__accessibility_element_get_focus();
GMEXPORT double __EXT_NATIVE__accessibility_element_listen(char* __arg_buffer, double __arg_buffer_length);
GMEXPORT double __EXT_NATIVE__accessibility_element_unlisten();
GMEXPORT double __EXT_NATIVE__accessibility_element_simulate(double element, double action);

