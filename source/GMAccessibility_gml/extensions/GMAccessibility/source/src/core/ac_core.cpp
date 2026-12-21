#include "ac_core.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <mutex>

namespace ac
{
    namespace
    {
        struct Waiting
        {
            Utterance u;
            SpeechCallback callback;
        };

        // The lock is never held while the platform or a callback is called
        std::mutex lock;
        using Guard = std::lock_guard<std::mutex>;

        bool started = false;

        std::vector<Element> elements;
        int next_element = 1, focused = 0;
        double space_w = 0, space_h = 0;
        bool space_aspect = false;
        ActionCallback on_action;

        std::deque<Waiting> queue;
        Waiting current;       // current.u.id == 0: nothing is spoken
        bool starting = false; // the queue is being worked on: only one thread at a time
        int next_utterance = 1;
        std::string voice;
        double rate = 1, pitch = 1, volume = 1;

        SettingsCallback on_settings;
        Settings told;
        Settings made_up; // simulated values; Unknown = not simulated

        void start()
        {
            {
                Guard g(lock);
                if (started) return;
                started = true;
            }
            platform::start();
        }

        bool good_text(std::string_view t) { return !t.empty() && t.size() <= kMaxText; }

        Element* find(int id)
        {
            for (auto& e : elements) if (e.id == id) return &e;
            return nullptr;
        }

        struct Field { const char* name; int Settings::*state; };
        const Field kFields[] = { { "screen_reader", &Settings::screen_reader }, { "reduce_motion", &Settings::reduce_motion }, { "high_contrast", &Settings::high_contrast },
            { "reduce_transparency", &Settings::reduce_transparency }, { "invert_colors", &Settings::invert_colors }, { "color_help", &Settings::color_help },
            { "bold_text", &Settings::bold_text }, { "captions", &Settings::captions }, { "mono_audio", &Settings::mono_audio }, { "dark_mode", &Settings::dark_mode } };

        // Starts the next text when nothing is spoken
        void next_text()
        {
            for (;;)
            {
                Utterance u;
                {
                    Guard g(lock);
                    if (starting || current.u.id != 0 || queue.empty()) return;
                    current = std::move(queue.front());
                    queue.pop_front();
                    u = current.u;
                    starting = true;
                }
                bool ok = platform::speak(u), late = false;
                SpeechCallback cb;
                {
                    Guard g(lock);
                    starting = false;
                    bool mine = current.u.id == u.id;
                    late = ok && !mine; // stopped (or over) while it started
                    if (!ok && mine)
                    {
                        cb = std::move(current.callback);
                        current = Waiting();
                    }
                }
                if (late) platform::speak_stop();
                if (cb) cb(SpeechFailed, u.id, 0, 0);
            }
        }

        // Stops everything that is spoken or waits
        void stop_texts()
        {
            std::vector<Waiting> gone;
            {
                Guard g(lock);
                if (current.u.id != 0) gone.push_back(std::move(current));
                current = Waiting();
                for (auto& w : queue) gone.push_back(std::move(w));
                queue.clear();
            }
            if (gone.empty()) return;
            platform::speak_stop();
            for (auto& w : gone) if (w.callback) w.callback(Stopped, w.u.id, 0, 0);
        }

        int factor(double v, double low, double high, double& into)
        {
            if (!std::isfinite(v) || v < low || v > high) return InvalidArgument;
            Guard g(lock);
            into = v;
            return Ok;
        }
    }

    // --- general --------------------------------------------------------------------------------------------------------------------------

    std::string version() { return std::string("GMAccessibility 1.0.0 (") + platform::name() + ")"; }

    void shutdown()
    {
        {
            Guard g(lock);
            if (!started) return;
            on_action = nullptr;
            on_settings = nullptr;
            queue.clear();
            current.callback = nullptr;
        }
        platform::watch(false);
        stop_texts();
        element_clear();
        platform::stop();
        Guard g(lock);
        started = false;
        voice.clear();
        rate = pitch = volume = 1;
        space_w = space_h = 0;
        made_up = Settings();
    }

    // --- screen reader --------------------------------------------------------------------------------------------------------------------

    bool reader_active() { start(); std::string n; return platform::reader(n) == On; }
    std::string reader_name() { start(); std::string n; platform::reader(n); return n; }

    int announce(std::string_view text, int priority)
    {
        if (!good_text(text) || priority < 0 || priority > 1) return InvalidArgument;
        start();
        return platform::announce(std::string(text), priority == 1);
    }

    int announce_stop() { start(); return platform::announce_stop(); }

    int say(std::string_view text, bool interrupt)
    {
        if (!good_text(text)) return InvalidArgument;
        if (reader_active()) return announce(text, interrupt ? 1 : 0);
        int id = speak(text, interrupt, nullptr);
        return id > 0 ? int(Ok) : id;
    }

    // --- settings -------------------------------------------------------------------------------------------------------------------------

    bool Settings::operator==(const Settings& o) const
    {
        for (const auto& f : kFields) if (this->*f.state != o.*f.state) return false;
        return reader_name == o.reader_name && std::abs(text_scale - o.text_scale) < 0.001 && simulated == o.simulated;
    }

    Settings settings()
    {
        start();
        Settings s = platform::settings();
        s.screen_reader = platform::reader(s.reader_name);
        Guard g(lock);
        if (made_up.simulated)
        {
            for (const auto& f : kFields) if (made_up.*f.state != Unknown) s.*f.state = made_up.*f.state;
            if (made_up.text_scale > 0) s.text_scale = made_up.text_scale;
            s.simulated = true;
        }
        return s;
    }

    int settings_listen(SettingsCallback callback)
    {
        if (!callback) return InvalidArgument;
        Settings s = settings();
        {
            Guard g(lock);
            on_settings = callback;
            told = s;
        }
        callback(s);
        platform::watch(true);
        return Ok;
    }

    void settings_unlisten()
    {
        {
            Guard g(lock);
            if (!on_settings) return;
            on_settings = nullptr;
        }
        platform::watch(false);
    }

    void settings_changed()
    {
        {
            Guard g(lock);
            if (!on_settings) return;
        }
        Settings s = settings();
        SettingsCallback cb;
        {
            Guard g(lock);
            if (!on_settings || s == told) return;
            told = s;
            cb = on_settings;
        }
        cb(s);
    }

    int simulate_setting(std::string_view name, double value)
    {
        if (!std::isfinite(value)) return InvalidArgument;
        {
            Guard g(lock);
            if (name == "text_scale")
            {
                if (value < 0.5 || value > 5) return InvalidArgument;
                made_up.text_scale = value;
            }
            else
            {
                const Field* field = nullptr;
                for (const auto& f : kFields) if (name == f.name) field = &f;
                if (!field || (value != 0 && value != 1)) return InvalidArgument;
                made_up.*(field->state) = int(value);
            }
            made_up.simulated = true;
        }
        settings_changed();
        return Ok;
    }

    void simulate_clear()
    {
        {
            Guard g(lock);
            made_up = Settings();
        }
        settings_changed();
    }

    // --- speech ---------------------------------------------------------------------------------------------------------------------------

    int voices(VoicesCallback callback)
    {
        if (!callback) return InvalidArgument;
        start();
        platform::voices(std::move(callback));
        return Ok;
    }

    int speak(std::string_view text, bool interrupt, SpeechCallback callback)
    {
        if (!good_text(text)) return InvalidArgument;
        start();
        if (interrupt) stop_texts();
        int id;
        {
            Guard g(lock);
            if (queue.size() >= kMaxQueue) return Failed;
            Waiting w;
            id = w.u.id = next_utterance++;
            w.u.text = std::string(text);
            w.u.voice = voice;
            w.u.rate = rate;
            w.u.pitch = pitch;
            w.u.volume = volume;
            w.callback = std::move(callback);
            queue.push_back(std::move(w));
        }
        next_text();
        return id;
    }

    void speech_event(int utterance, int event, int byte_position, int byte_length)
    {
        SpeechCallback cb;
        int position = 0, length = 0;
        {
            Guard g(lock);
            if (utterance == 0 || current.u.id != utterance) return; // it was stopped meanwhile
            if (event == Word)
            {
                // bytes -> letters, counted from 1
                const std::string& t = current.u.text;
                int size = int(t.size()), from = std::clamp(byte_position, 0, size), to = std::clamp(byte_position + byte_length, from, size);
                for (int i = 0; i < to; i++)
                {
                    if ((t[i] & 0xC0) == 0x80) continue;
                    if (i < from) position++; else length++;
                }
                position++;
                if (length == 0) return;
            }
            cb = current.callback;
            if (event >= Finished) current = Waiting();
        }
        if (cb) cb(event, utterance, position, length);
        if (event >= Finished) next_text();
    }

    int speak_stop() { start(); stop_texts(); return Ok; }
    int speak_pause() { start(); return platform::speak_pause(); }
    int speak_resume() { start(); return platform::speak_resume(); }
    bool speaking() { Guard g(lock); return current.u.id != 0 || !queue.empty(); }

    int set_voice(std::string_view id)
    {
        if (id.size() > 1024) return InvalidArgument;
        Guard g(lock);
        voice = std::string(id);
        return Ok;
    }
    int set_rate(double v) { return factor(v, 0.25, 4, rate); }
    int set_pitch(double v) { return factor(v, 0.5, 2, pitch); }
    int set_volume(double v) { return factor(v, 0, 1, volume); }

    // --- elements -------------------------------------------------------------------------------------------------------------------------

    std::string Element::value_text() const
    {
        if (!value.empty() || !ranged) return value;
        return number(now);
    }

    int element_add(int role, std::string_view label)
    {
        if (role < 0 || role >= RoleCount || label.size() > kMaxText) return InvalidArgument;
        start();
        int id;
        {
            Guard g(lock);
            if (int(elements.size()) >= kMaxElements) return Failed;
            Element e;
            id = e.id = next_element++;
            e.role = role;
            e.label = std::string(label);
            elements.push_back(std::move(e));
        }
        platform::element_changed(id, Structure);
        return id;
    }

    int element_remove(int id)
    {
        {
            Guard g(lock);
            auto at = std::find_if(elements.begin(), elements.end(), [id](const Element& e) { return e.id == id; });
            if (at == elements.end()) return NotFound;
            elements.erase(at);
            if (focused == id) focused = 0;
        }
        platform::element_changed(id, Structure);
        return Ok;
    }

    void element_clear()
    {
        {
            Guard g(lock);
            if (elements.empty()) return;
            elements.clear();
            focused = 0;
        }
        platform::element_changed(0, Structure);
    }

    bool element_exists(int id) { Guard g(lock); return find(id) != nullptr; }
    int element_count() { Guard g(lock); return int(elements.size()); }

    int element_space(double w, double h, bool keep_aspect)
    {
        if (!std::isfinite(w) || !std::isfinite(h) || w < 0 || h < 0 || (w == 0) != (h == 0)) return InvalidArgument;
        {
            Guard g(lock);
            if (w == space_w && h == space_h && keep_aspect == space_aspect) return Ok;
            space_w = w;
            space_h = h;
            space_aspect = keep_aspect;
            if (elements.empty()) return Ok;
        }
        platform::element_changed(0, Place);
        return Ok;
    }

    int element_rect(int id, double x, double y, double w, double h)
    {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w) || !std::isfinite(h) || w < 0 || h < 0) return InvalidArgument;
        {
            Guard g(lock);
            Element* e = find(id);
            if (!e) return NotFound;
            if (e->placed && e->x == x && e->y == y && e->w == w && e->h == h) return Ok;
            e->x = x; e->y = y; e->w = w; e->h = h;
            e->placed = true;
        }
        platform::element_changed(id, Place);
        return Ok;
    }

    int element_text(int id, int which, std::string_view text)
    {
        if (text.size() > kMaxText) return InvalidArgument;
        {
            Guard g(lock);
            Element* e = find(id);
            if (!e) return NotFound;
            std::string& into = which == 0 ? e->label : which == 1 ? e->hint : e->value;
            if (into == text) return Ok;
            into = std::string(text);
        }
        platform::element_changed(id, which == 2 ? Value : Label);
        return Ok;
    }

    int element_range(int id, double now, double minimum, double maximum)
    {
        if (!std::isfinite(now) || !std::isfinite(minimum) || !std::isfinite(maximum) || minimum >= maximum || now < minimum || now > maximum) return InvalidArgument;
        {
            Guard g(lock);
            Element* e = find(id);
            if (!e) return NotFound;
            if (e->role != Slider && e->role != ProgressBar) return InvalidArgument;
            if (e->ranged && e->now == now && e->minimum == minimum && e->maximum == maximum) return Ok;
            e->ranged = true;
            e->now = now; e->minimum = minimum; e->maximum = maximum;
        }
        platform::element_changed(id, Value);
        return Ok;
    }

    int element_flag(int id, int which, bool on)
    {
        {
            Guard g(lock);
            Element* e = find(id);
            if (!e) return NotFound;
            if (which == 1 && e->role != CheckBox && e->role != RadioButton) return InvalidArgument;
            if (which == 2 && e->role != MenuItem && e->role != Tab) return InvalidArgument;
            bool& into = which == 0 ? e->enabled : which == 1 ? e->checked : e->selected;
            if (into == on) return Ok;
            into = on;
        }
        platform::element_changed(id, StateChange);
        return Ok;
    }

    int element_focus(int id)
    {
        {
            Guard g(lock);
            if (id != 0 && !find(id)) return NotFound;
            if (focused == id) return Ok;
            focused = id;
        }
        platform::element_focused(id);
        return Ok;
    }

    int element_get_focus() { Guard g(lock); return focused; }

    int element_listen(ActionCallback callback)
    {
        if (!callback) return InvalidArgument;
        start();
        Guard g(lock);
        on_action = std::move(callback);
        return Ok;
    }

    void element_unlisten() { Guard g(lock); on_action = nullptr; }

    int element_simulate(int id, int action)
    {
        if (action < 0 || action >= ActionCount) return InvalidArgument;
        if (!element_exists(id)) return NotFound;
        return reader_action(id, action) ? Ok : Failed;
    }

    bool reader_action(int id, int action)
    {
        ActionCallback cb;
        {
            Guard g(lock);
            Element* e = find(id);
            if (!e) return false;
            if (action == Focus)
            {
                if (focused == id) return true; // the echo of the game's own accessibility_element_focus
                focused = id;
            }
            else if (!e->enabled || (action == Activate ? !e->can_activate() : e->role != Slider)) return false;
            cb = on_action;
        }
        if (cb) cb(action, id);
        return true;
    }

    bool get_element(int id, Element& out)
    {
        Guard g(lock);
        Element* e = find(id);
        if (e) out = *e;
        return e != nullptr;
    }

    std::vector<int> element_ids()
    {
        Guard g(lock);
        std::vector<int> ids;
        for (const auto& e : elements) ids.push_back(e.id);
        return ids;
    }

    // With the lock held: an element's rectangle in the window's pixels
    static Rect placed(const Element& e, double window_w, double window_h)
    {
        if (space_w <= 0) return { e.x, e.y, e.w, e.h };
        double sx = window_w / space_w, sy = window_h / space_h, left = 0, top = 0;
        if (space_aspect)
        {
            sx = sy = std::min(sx, sy);
            left = (window_w - space_w * sx) / 2;
            top = (window_h - space_h * sy) / 2;
        }
        return { left + e.x * sx, top + e.y * sy, e.w * sx, e.h * sy };
    }

    Rect place(const Element& e, double window_w, double window_h)
    {
        Guard g(lock);
        return placed(e, window_w, window_h);
    }

    int element_at(double x, double y, double window_w, double window_h)
    {
        Guard g(lock);
        for (auto e = elements.rbegin(); e != elements.rend(); ++e)
        {
            if (!e->placed) continue;
            Rect r = placed(*e, window_w, window_h);
            if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return e->id;
        }
        return 0;
    }

    // --- tools ----------------------------------------------------------------------------------------------------------------------------

    std::string number(double v)
    {
        char b[400];
        std::snprintf(b, sizeof b, "%.2f", v);
        std::string s = b;
        for (char& c : s) if (c == ',') c = '.'; // whatever the language of the system
        while (s.back() == '0') s.pop_back();
        if (s.back() == '.') s.pop_back();
        return s.empty() || s == "-" || s == "-0" ? "0" : s;
    }

    std::u16string to_utf16(std::string_view t)
    {
        std::u16string out;
        for (std::size_t i = 0; i < t.size();)
        {
            unsigned c = static_cast<unsigned char>(t[i]);
            std::size_t more = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : 9;
            bool good = more < 9 && i + more < t.size();
            unsigned v = more == 0 ? c : c & (0x3Fu >> (more < 4 ? more : 0));
            for (std::size_t k = 1; good && k <= more; k++)
            {
                unsigned n = static_cast<unsigned char>(t[i + k]);
                if ((n & 0xC0) != 0x80) good = false;
                v = (v << 6) | (n & 0x3F);
            }
            if (!good || v > 0x10FFFF || (v >= 0xD800 && v < 0xE000))
            {
                out += char16_t(0xFFFD);
                i++;
                continue;
            }
            if (v >= 0x10000)
            {
                v -= 0x10000;
                out += char16_t(0xD800 + (v >> 10));
                out += char16_t(0xDC00 + (v & 0x3FF));
            }
            else out += char16_t(v);
            i += 1 + more;
        }
        return out;
    }

    std::string from_utf16(const char16_t* t, std::size_t n)
    {
        std::string out;
        for (std::size_t i = 0; i < n; i++)
        {
            unsigned v = t[i];
            if (v >= 0xD800 && v < 0xDC00 && i + 1 < n && t[i + 1] >= 0xDC00 && t[i + 1] < 0xE000)
            {
                v = 0x10000 + ((v - 0xD800) << 10) + (t[i + 1] - 0xDC00u);
                i++;
            }
            else if (v >= 0xD800 && v < 0xE000) v = 0xFFFD;
            if (v < 0x80) out += char(v);
            else if (v < 0x800) { out += char(0xC0 | (v >> 6)); out += char(0x80 | (v & 0x3F)); }
            else if (v < 0x10000) { out += char(0xE0 | (v >> 12)); out += char(0x80 | ((v >> 6) & 0x3F)); out += char(0x80 | (v & 0x3F)); }
            else { out += char(0xF0 | (v >> 18)); out += char(0x80 | ((v >> 12) & 0x3F)); out += char(0x80 | ((v >> 6) & 0x3F)); out += char(0x80 | (v & 0x3F)); }
        }
        return out;
    }

    std::size_t utf16_to_byte(std::string_view t, std::size_t units)
    {
        std::size_t i = 0;
        while (i < t.size() && units > 0)
        {
            std::size_t take = static_cast<unsigned char>(t[i]) >= 0xF0 ? 2 : 1;
            i++;
            while (i < t.size() && (t[i] & 0xC0) == 0x80) i++;
            units = units > take ? units - take : 0;
        }
        return i;
    }
}
