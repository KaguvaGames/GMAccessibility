// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName};

import java.nio.ByteBuffer;
import java.util.*;
import ${YYAndroidPackageName}.GMExtWire;
import ${YYAndroidPackageName}.GMExtWire.GMFunction;
import ${YYAndroidPackageName}.GMExtWire.GMValue;
import ${YYAndroidPackageName}.records.*;
import ${YYAndroidPackageName}.codecs.*;
import ${YYAndroidPackageName}.enums.*;

public abstract class GMAccessibilityInternal extends RunnerSocial implements GMAccessibilityInterface {

    private final GMExtWire.DispatchQueue __dispatch_queue = new GMExtWire.DispatchQueue();
    public double __EXT_NATIVE__GMAccessibility_invocation_handler(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        return __dispatch_queue.fetch(__ret_buffer);
    }

    public String __EXT_NATIVE__accessibility_get_version()
    {
        String __result = accessibility_get_version();
        return __result;
    }

    public double __EXT_NATIVE__accessibility_shutdown()
    {
        accessibility_shutdown();
        return 0;
    }

    public double __EXT_NATIVE__accessibility_screen_reader_active()
    {
        boolean __result = accessibility_screen_reader_active();
        return __result ? 1.0 : 0.0;
    }

    public String __EXT_NATIVE__accessibility_screen_reader_name()
    {
        String __result = accessibility_screen_reader_name();
        return __result;
    }

    public double __EXT_NATIVE__accessibility_announce(String text, double priority)
    {
        int __result = accessibility_announce(text, (int)priority);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_announce_stop()
    {
        int __result = accessibility_announce_stop();
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_say(String text, double interrupt)
    {
        int __result = accessibility_say(text, interrupt != 0);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_get_settings(ByteBuffer __ret_buffer, double __ret_buffer_length)
    {
        AccessibilitySettings __result = accessibility_get_settings();

        GMExtWire.order(__ret_buffer);
        GMExtWire.IByteWriter __ret_buffer_writer = new GMExtWire.GMBufferWriter(__ret_buffer);
        // return: __result, type: struct AccessibilitySettings
        AccessibilitySettingsCodec.write(__ret_buffer_writer, __result);

        return 0;
    }

    public double __EXT_NATIVE__accessibility_settings_listen(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        GMExtWire.order(__arg_buffer);

        // field: callback, type: Function
        GMFunction callback = GMExtWire.readGMFunction(__arg_buffer, __dispatch_queue);

        int __result = accessibility_settings_listen(callback);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_settings_unlisten()
    {
        accessibility_settings_unlisten();
        return 0;
    }

    public double __EXT_NATIVE__accessibility_simulate_setting(String name, double value)
    {
        int __result = accessibility_simulate_setting(name, (double)value);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_simulate_clear()
    {
        accessibility_simulate_clear();
        return 0;
    }

    public double __EXT_NATIVE__accessibility_tts_get_voices(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        GMExtWire.order(__arg_buffer);

        // field: callback, type: Function
        GMFunction callback = GMExtWire.readGMFunction(__arg_buffer, __dispatch_queue);

        int __result = accessibility_tts_get_voices(callback);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_speak(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        GMExtWire.order(__arg_buffer);

        // field: text, type: String
        String text = GMExtWire.readString(__arg_buffer);

        // field: interrupt, type: Bool
        boolean interrupt = GMExtWire.readBool(__arg_buffer);

        // field: callback, type: optional<Function>
        java.util.Optional<GMFunction> callback = java.util.Optional.empty();
        if (GMExtWire.readBool(__arg_buffer))
        {
            GMFunction __opt_callback = GMExtWire.readGMFunction(__arg_buffer, __dispatch_queue);
            callback = java.util.Optional.of(__opt_callback);
        }

        int __result = accessibility_tts_speak(text, interrupt, callback);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_stop()
    {
        int __result = accessibility_tts_stop();
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_pause()
    {
        int __result = accessibility_tts_pause();
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_resume()
    {
        int __result = accessibility_tts_resume();
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_is_speaking()
    {
        boolean __result = accessibility_tts_is_speaking();
        return __result ? 1.0 : 0.0;
    }

    public double __EXT_NATIVE__accessibility_tts_set_voice(String id)
    {
        int __result = accessibility_tts_set_voice(id);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_set_rate(double rate)
    {
        int __result = accessibility_tts_set_rate((double)rate);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_set_pitch(double pitch)
    {
        int __result = accessibility_tts_set_pitch((double)pitch);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_tts_set_volume(double volume)
    {
        int __result = accessibility_tts_set_volume((double)volume);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_add(double role, String label)
    {
        int __result = accessibility_element_add((int)role, label);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_remove(double element)
    {
        int __result = accessibility_element_remove((int)element);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_clear()
    {
        accessibility_element_clear();
        return 0;
    }

    public double __EXT_NATIVE__accessibility_element_exists(double element)
    {
        boolean __result = accessibility_element_exists((int)element);
        return __result ? 1.0 : 0.0;
    }

    public double __EXT_NATIVE__accessibility_element_count()
    {
        int __result = accessibility_element_count();
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_space(double width, double height, double keep_aspect)
    {
        int __result = accessibility_element_set_space((double)width, (double)height, keep_aspect != 0);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_rect(double element, double x, double y, double width, double height)
    {
        int __result = accessibility_element_set_rect((int)element, (double)x, (double)y, (double)width, (double)height);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_label(double element, String label)
    {
        int __result = accessibility_element_set_label((int)element, label);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_hint(double element, String hint)
    {
        int __result = accessibility_element_set_hint((int)element, hint);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_value(double element, String value)
    {
        int __result = accessibility_element_set_value((int)element, value);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_range(double element, double now, double minimum, double maximum)
    {
        int __result = accessibility_element_set_range((int)element, (double)now, (double)minimum, (double)maximum);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_enabled(double element, double enabled)
    {
        int __result = accessibility_element_set_enabled((int)element, enabled != 0);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_checked(double element, double checked)
    {
        int __result = accessibility_element_set_checked((int)element, checked != 0);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_set_selected(double element, double selected)
    {
        int __result = accessibility_element_set_selected((int)element, selected != 0);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_focus(double element)
    {
        int __result = accessibility_element_focus((int)element);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_get_focus()
    {
        int __result = accessibility_element_get_focus();
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_listen(ByteBuffer __arg_buffer, double __arg_buffer_length)
    {
        GMExtWire.order(__arg_buffer);

        // field: callback, type: Function
        GMFunction callback = GMExtWire.readGMFunction(__arg_buffer, __dispatch_queue);

        int __result = accessibility_element_listen(callback);
        return (double)__result;
    }

    public double __EXT_NATIVE__accessibility_element_unlisten()
    {
        accessibility_element_unlisten();
        return 0;
    }

    public double __EXT_NATIVE__accessibility_element_simulate(double element, double action)
    {
        int __result = accessibility_element_simulate((int)element, (int)action);
        return (double)__result;
    }

}