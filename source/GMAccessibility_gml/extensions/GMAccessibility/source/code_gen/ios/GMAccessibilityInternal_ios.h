// ##### extgen :: Auto-generated file do not edit!! #####

#import <Foundation/Foundation.h>

@interface GMAccessibilityInternal : NSObject
- (char*)__EXT_NATIVE__accessibility_get_version;
- (double)__EXT_NATIVE__accessibility_shutdown;
- (double)__EXT_NATIVE__accessibility_screen_reader_active;
- (char*)__EXT_NATIVE__accessibility_screen_reader_name;
- (double)__EXT_NATIVE__accessibility_announce:(char*)text arg1:(double)priority;
- (double)__EXT_NATIVE__accessibility_announce_stop;
- (double)__EXT_NATIVE__accessibility_say:(char*)text arg1:(double)interrupt;
- (double)__EXT_NATIVE__accessibility_get_settings:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
- (double)__EXT_NATIVE__accessibility_settings_listen:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__accessibility_settings_unlisten;
- (double)__EXT_NATIVE__accessibility_simulate_setting:(char*)name arg1:(double)value;
- (double)__EXT_NATIVE__accessibility_simulate_clear;
- (double)__EXT_NATIVE__accessibility_tts_get_voices:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__accessibility_tts_speak:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__accessibility_tts_stop;
- (double)__EXT_NATIVE__accessibility_tts_pause;
- (double)__EXT_NATIVE__accessibility_tts_resume;
- (double)__EXT_NATIVE__accessibility_tts_is_speaking;
- (double)__EXT_NATIVE__accessibility_tts_set_voice:(char*)id;
- (double)__EXT_NATIVE__accessibility_tts_set_rate:(double)rate;
- (double)__EXT_NATIVE__accessibility_tts_set_pitch:(double)pitch;
- (double)__EXT_NATIVE__accessibility_tts_set_volume:(double)volume;
- (double)__EXT_NATIVE__accessibility_element_add:(double)role arg1:(char*)label;
- (double)__EXT_NATIVE__accessibility_element_remove:(double)element;
- (double)__EXT_NATIVE__accessibility_element_clear;
- (double)__EXT_NATIVE__accessibility_element_exists:(double)element;
- (double)__EXT_NATIVE__accessibility_element_count;
- (double)__EXT_NATIVE__accessibility_element_set_space:(double)width arg1:(double)height arg2:(double)keep_aspect;
- (double)__EXT_NATIVE__accessibility_element_set_rect:(double)element arg1:(double)x arg2:(double)y arg3:(double)width arg4:(double)height;
- (double)__EXT_NATIVE__accessibility_element_set_label:(double)element arg1:(char*)label;
- (double)__EXT_NATIVE__accessibility_element_set_hint:(double)element arg1:(char*)hint;
- (double)__EXT_NATIVE__accessibility_element_set_value:(double)element arg1:(char*)value;
- (double)__EXT_NATIVE__accessibility_element_set_range:(double)element arg1:(double)now arg2:(double)minimum arg3:(double)maximum;
- (double)__EXT_NATIVE__accessibility_element_set_enabled:(double)element arg1:(double)enabled;
- (double)__EXT_NATIVE__accessibility_element_set_checked:(double)element arg1:(double)checked;
- (double)__EXT_NATIVE__accessibility_element_set_selected:(double)element arg1:(double)selected;
- (double)__EXT_NATIVE__accessibility_element_focus:(double)element;
- (double)__EXT_NATIVE__accessibility_element_get_focus;
- (double)__EXT_NATIVE__accessibility_element_listen:(char*)__arg_buffer arg1:(double)__arg_buffer_length;
- (double)__EXT_NATIVE__accessibility_element_unlisten;
- (double)__EXT_NATIVE__accessibility_element_simulate:(double)element arg1:(double)action;
- (double)__EXT_NATIVE__GMAccessibility_invocation_handler:(char*)__ret_buffer arg1:(double)__ret_buffer_length;
@end

