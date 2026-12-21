// ##### extgen :: Auto-generated file do not edit!! #####

package ${YYAndroidPackageName};
import ${YYAndroidPackageName}.GMExtWire.GMFunction;
import ${YYAndroidPackageName}.GMExtWire.GMValue;
import ${YYAndroidPackageName}.enums.*;
import ${YYAndroidPackageName}.records.*;

import java.util.Optional;
import java.util.List;

public interface GMAccessibilityInterface {
    public String accessibility_get_version();
    public void accessibility_shutdown();
    public boolean accessibility_screen_reader_active();
    public String accessibility_screen_reader_name();
    public int accessibility_announce(String text, int priority);
    public int accessibility_announce_stop();
    public int accessibility_say(String text, boolean interrupt);
    public AccessibilitySettings accessibility_get_settings();
    public int accessibility_settings_listen(GMFunction callback);
    public void accessibility_settings_unlisten();
    public int accessibility_simulate_setting(String name, double value);
    public void accessibility_simulate_clear();
    public int accessibility_tts_get_voices(GMFunction callback);
    public int accessibility_tts_speak(String text, boolean interrupt, java.util.Optional<GMFunction> callback);
    public int accessibility_tts_stop();
    public int accessibility_tts_pause();
    public int accessibility_tts_resume();
    public boolean accessibility_tts_is_speaking();
    public int accessibility_tts_set_voice(String id);
    public int accessibility_tts_set_rate(double rate);
    public int accessibility_tts_set_pitch(double pitch);
    public int accessibility_tts_set_volume(double volume);
    public int accessibility_element_add(int role, String label);
    public int accessibility_element_remove(int element);
    public void accessibility_element_clear();
    public boolean accessibility_element_exists(int element);
    public int accessibility_element_count();
    public int accessibility_element_set_space(double width, double height, boolean keep_aspect);
    public int accessibility_element_set_rect(int element, double x, double y, double width, double height);
    public int accessibility_element_set_label(int element, String label);
    public int accessibility_element_set_hint(int element, String hint);
    public int accessibility_element_set_value(int element, String value);
    public int accessibility_element_set_range(int element, double now, double minimum, double maximum);
    public int accessibility_element_set_enabled(int element, boolean enabled);
    public int accessibility_element_set_checked(int element, boolean checked);
    public int accessibility_element_set_selected(int element, boolean selected);
    public int accessibility_element_focus(int element);
    public int accessibility_element_get_focus();
    public int accessibility_element_listen(GMFunction callback);
    public void accessibility_element_unlisten();
    public int accessibility_element_simulate(int element, int action);
}