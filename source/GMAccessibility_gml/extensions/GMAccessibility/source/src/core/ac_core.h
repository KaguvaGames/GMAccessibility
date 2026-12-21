// The part that is the same on Windows, macOS, Linux and iOS: checks the arguments, keeps the elements and the queue of texts, and calls the
// game's callbacks. Android (GMAccessibility.java) and HTML5 (GMAccessibility.js) follow the same rules in their own language.
#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace ac
{
    enum Error { Ok = 0, Unsupported = -1, InvalidArgument = -2, NoScreenReader = -3, NotFound = -4, NoVoice = -5, Failed = -6 };
    enum State { Unknown = -1, Off = 0, On = 1 };
    enum Role { Text, Heading, Button, CheckBox, RadioButton, Slider, ProgressBar, Image, MenuItem, Tab, RoleCount };
    enum Action { Focus, Activate, Increment, Decrement, ActionCount };
    enum SpeechEvent { Started, Word, Finished, Stopped, SpeechFailed };
    // What changed in an element, for the platform
    enum Change { Structure, Label, Value, StateChange, Place };

    constexpr std::size_t kMaxText = 32768;
    constexpr std::size_t kMaxQueue = 256;
    constexpr int kMaxElements = 4096;

    struct Settings
    {
        int screen_reader = Unknown;
        std::string reader_name;
        int reduce_motion = Unknown, high_contrast = Unknown, reduce_transparency = Unknown, invert_colors = Unknown, color_help = Unknown;
        int bold_text = Unknown, captions = Unknown, mono_audio = Unknown, dark_mode = Unknown;
        double text_scale = -1;
        bool simulated = false;
        bool operator==(const Settings& o) const;
    };

    struct Voice
    {
        std::string id, name, language;
        bool is_default = false, online = false;
    };

    struct Utterance
    {
        int id = 0;
        std::string text, voice;
        double rate = 1, pitch = 1, volume = 1;
    };

    struct Element
    {
        int id = 0, role = Button;
        std::string label, hint, value;
        double x = 0, y = 0, w = 0, h = 0;
        bool placed = false;
        double now = 0, minimum = 0, maximum = 0;
        bool ranged = false;
        bool enabled = true, checked = false, selected = false;

        bool can_activate() const { return role == Button || role == CheckBox || role == RadioButton || role == MenuItem || role == Tab; }
        // The value as text: the game's own, or the number of the range
        std::string value_text() const;
    };

    struct Rect { double x, y, w, h; };

    // --- what the game's calls do ---------------------------------------------------------------------------------------------------------
    using SpeechCallback = std::function<void(int event, int utterance, int position, int length)>;
    using ActionCallback = std::function<void(int action, int element)>;
    using SettingsCallback = std::function<void(const Settings&)>;
    using VoicesCallback = std::function<void(bool success, const std::vector<Voice>&)>;

    std::string version();
    void shutdown();
    bool reader_active();
    std::string reader_name();
    int announce(std::string_view text, int priority);
    int announce_stop();
    int say(std::string_view text, bool interrupt);

    Settings settings();
    int settings_listen(SettingsCallback callback);
    void settings_unlisten();
    int simulate_setting(std::string_view name, double value);
    void simulate_clear();

    int voices(VoicesCallback callback);
    int speak(std::string_view text, bool interrupt, SpeechCallback callback);
    int speak_stop();
    int speak_pause();
    int speak_resume();
    bool speaking();
    int set_voice(std::string_view id);
    int set_rate(double v);
    int set_pitch(double v);
    int set_volume(double v);

    int element_add(int role, std::string_view label);
    int element_remove(int id);
    void element_clear();
    bool element_exists(int id);
    int element_count();
    int element_space(double w, double h, bool keep_aspect);
    int element_rect(int id, double x, double y, double w, double h);
    int element_text(int id, int which, std::string_view text); // which: 0 label, 1 hint, 2 value
    int element_range(int id, double now, double minimum, double maximum);
    int element_flag(int id, int which, bool on); // which: 0 enabled, 1 checked, 2 selected
    int element_focus(int id);
    int element_get_focus();
    int element_listen(ActionCallback callback);
    void element_unlisten();
    int element_simulate(int id, int action);

    // --- what the platforms ask and tell. Call these without holding a lock of your own: they may call back into the platform --------------
    bool get_element(int id, Element& out);
    std::vector<int> element_ids();
    // Where the element is on a window of this size
    Rect place(const Element& e, double window_w, double window_h);
    int element_at(double x, double y, double window_w, double window_h);
    // The screen reader did something. false when that is not possible (gone, disabled, wrong role)
    bool reader_action(int id, int action);
    void speech_event(int utterance, int event, int byte_position = 0, int byte_length = 0);
    // Looks at the settings again and calls the listener when they are different
    void settings_changed();

    // --- small tools ----------------------------------------------------------------------------------------------------------------------
    std::string from_utf16(const char16_t* text, std::size_t length);
    std::u16string to_utf16(std::string_view text);
    // Position in UTF-16 units -> position in bytes of the same text
    std::size_t utf16_to_byte(std::string_view text, std::size_t units);
    std::string number(double v);

    namespace platform
    {
        const char* name();
        // Once, before anything else, on the game's thread; again after stop()
        void start();
        void stop();

        // On, Off or Unknown, and its name
        int reader(std::string& name);
        int announce(const std::string& text, bool assertive);
        int announce_stop();

        Settings settings();
        // While true: call settings_changed() when something may be different
        void watch(bool on);

        // Calls the function exactly once, later or now, on any thread
        void voices(VoicesCallback callback);
        // Starts to speak and returns. Every text that it took gets its final speech_event, unless speak_stop came first. false = it cannot
        bool speak(const Utterance& u);
        void speak_stop();
        int speak_pause();
        int speak_resume();

        void element_changed(int id, Change what);
        void element_focused(int id);
    }
}
