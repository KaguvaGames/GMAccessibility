// Linux: AT-SPI for announcements and elements (Orca), speech-dispatcher for speech, the desktop portal for the settings.
//
// libdbus-1, libspeechd and libxcb are loaded while the game runs, so a computer without them only loses the feature. AT-SPI has a thread of
// its own that answers the screen reader's questions; speech has another, because starting the speech service can take seconds.
#ifdef __linux__
#include <dirent.h>
#include <dlfcn.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <xcb/xcb.h> // only the types

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

#include "../core/ac_core.h"

namespace ac
{
    namespace
    {
        using Clock = std::chrono::steady_clock;

        // ---------------------------------------------------------------------------------------------------------------------------------
        // The part of libdbus-1 that this file uses
        // ---------------------------------------------------------------------------------------------------------------------------------

        struct DBusConnection;
        struct DBusMessage;
        struct DBusError { const char* name; const char* message; unsigned int bits; void* padding; };
        struct alignas(16) Iter { char room[160]; }; // DBusMessageIter is 72 bytes
        using Filter = int (*)(DBusConnection*, DBusMessage*, void*);
        constexpr int kHandled = 0, kNotYet = 1, kMethodCall = 1, kDataRemains = 0;

#define AC_DBUS(X) \
    X(threads_init_default, int, ()) X(error_init, void, (DBusError*)) X(error_free, void, (DBusError*)) \
    X(bus_get_private, DBusConnection*, (int, DBusError*)) X(bus_register, unsigned, (DBusConnection*, DBusError*)) X(bus_get_unique_name, const char*, (DBusConnection*)) \
    X(connection_open_private, DBusConnection*, (const char*, DBusError*)) X(connection_close, void, (DBusConnection*)) X(connection_unref, void, (DBusConnection*)) \
    X(connection_set_exit_on_disconnect, void, (DBusConnection*, unsigned)) X(connection_get_is_connected, unsigned, (DBusConnection*)) \
    X(connection_add_filter, unsigned, (DBusConnection*, Filter, void*, void (*)(void*))) X(connection_get_unix_fd, unsigned, (DBusConnection*, int*)) \
    X(connection_read_write, unsigned, (DBusConnection*, int)) X(connection_dispatch, int, (DBusConnection*)) X(connection_flush, void, (DBusConnection*)) \
    X(connection_send, unsigned, (DBusConnection*, DBusMessage*, unsigned*)) \
    X(connection_send_with_reply_and_block, DBusMessage*, (DBusConnection*, DBusMessage*, int, DBusError*)) \
    X(message_new_method_call, DBusMessage*, (const char*, const char*, const char*, const char*)) X(message_new_method_return, DBusMessage*, (DBusMessage*)) \
    X(message_new_error, DBusMessage*, (DBusMessage*, const char*, const char*)) X(message_new_signal, DBusMessage*, (const char*, const char*, const char*)) \
    X(message_unref, void, (DBusMessage*)) X(message_get_type, int, (DBusMessage*)) X(message_get_path, const char*, (DBusMessage*)) \
    X(message_get_interface, const char*, (DBusMessage*)) X(message_get_member, const char*, (DBusMessage*)) \
    X(message_iter_init, unsigned, (DBusMessage*, Iter*)) X(message_iter_init_append, void, (DBusMessage*, Iter*)) X(message_iter_next, unsigned, (Iter*)) \
    X(message_iter_get_arg_type, int, (Iter*)) X(message_iter_get_basic, void, (Iter*, void*)) X(message_iter_recurse, void, (Iter*, Iter*)) \
    X(message_iter_append_basic, unsigned, (Iter*, int, const void*)) X(message_iter_open_container, unsigned, (Iter*, int, const char*, Iter*)) \
    X(message_iter_close_container, unsigned, (Iter*, Iter*)) X(validate_utf8, unsigned, (const char*, DBusError*))

        struct Dbus
        {
#define X(name, result, args) result(*name) args = nullptr;
            AC_DBUS(X)
#undef X
            bool ok = false;
            Dbus()
            {
                void* m = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
                if (!m) return;
                ok = true;
#define X(name, result, args) ok = (name = reinterpret_cast<result(*) args>(dlsym(m, "dbus_" #name))) != nullptr && ok;
                AC_DBUS(X)
#undef X
                if (ok) threads_init_default();
            }
        };
        const Dbus& dbus() { static const Dbus* d = new Dbus; return *d; }

        // Broken text or a zero in the middle would make libdbus end the program
        std::string clean(const std::string& t)
        {
            std::string s = t.substr(0, t.find('\0'));
            if (dbus().validate_utf8(s.c_str(), nullptr)) return s;
            std::u16string u = to_utf16(s);
            s = from_utf16(u.data(), u.size());
            return dbus().validate_utf8(s.c_str(), nullptr) ? s : std::string();
        }

        // Writes the values of one message
        struct Out
        {
            Iter it;
            Out() = default;
            explicit Out(DBusMessage* m) { dbus().message_iter_init_append(m, &it); }
            void basic(int type, const void* v) { dbus().message_iter_append_basic(&it, type, v); }
            void s(const std::string& t) { std::string c = clean(t); const char* p = c.c_str(); basic('s', &p); }
            void o(const char* path) { basic('o', &path); }
            void i(int v) { basic('i', &v); }
            void u(unsigned v) { basic('u', &v); }
            void n(short v) { basic('n', &v); }
            void d(double v) { basic('d', &v); }
            void b(bool v) { unsigned x = v; basic('b', &x); }
            template<class F> void box(int type, const char* signature, F fill)
            {
                Out in;
                dbus().message_iter_open_container(&it, type, signature, &in.it);
                fill(in);
                dbus().message_iter_close_container(&it, &in.it);
            }
            template<class F> void array(const char* signature, F fill) { box('a', signature, fill); }
            template<class F> void structure(F fill) { box('r', nullptr, fill); }
            template<class F> void variant(const char* signature, F fill) { box('v', signature, fill); }
        };

        // Reads them
        struct In
        {
            Iter it;
            bool any;
            explicit In(DBusMessage* m) { any = dbus().message_iter_init(m, &it); }
            int type() { return any ? dbus().message_iter_get_arg_type(&it) : 0; }
            void next() { if (any) any = dbus().message_iter_next(&it); }
            int integer()
            {
                int v = 0;
                if (type() == 'i' || type() == 'u' || type() == 'b') dbus().message_iter_get_basic(&it, &v);
                next();
                return v;
            }
            std::string string()
            {
                const char* p = nullptr;
                if (type() == 's' || type() == 'o') dbus().message_iter_get_basic(&it, &p);
                std::string s = p ? p : "";
                next();
                return s;
            }
            // A number out of however many variants it is packed in. fallback when it is something else
            double value(double fallback)
            {
                Iter at = it;
                int t = type();
                for (int depth = 0; t == 'v' && depth < 4; depth++)
                {
                    Iter in;
                    dbus().message_iter_recurse(&at, &in);
                    at = in;
                    t = dbus().message_iter_get_arg_type(&at);
                }
                if (t == 'i' || t == 'u' || t == 'b')
                {
                    int v = 0;
                    dbus().message_iter_get_basic(&at, &v);
                    return v;
                }
                if (t != 'd') return fallback;
                double v = 0;
                dbus().message_iter_get_basic(&at, &v);
                return v;
            }
        };

        // ---------------------------------------------------------------------------------------------------------------------------------
        // Where the game's window is, and whether it is the active one (X11 or XWayland)
        // ---------------------------------------------------------------------------------------------------------------------------------

        struct Window
        {
            bool known = false, active = true;
            int x = 0, y = 0, w = 0, h = 0;
            bool operator==(const Window& o) const { return known == o.known && active == o.active && x == o.x && y == o.y && w == o.w && h == o.h; }
        };

        // GameMaker's window doesn't say which program it belongs to, but OpenGL knows the window that the game's thread draws in
        std::atomic<unsigned long> drawn_window{ 0 };
        void look_for_window()
        {
            if (drawn_window) return;
            void* f = dlsym(RTLD_DEFAULT, "glXGetCurrentDrawable");
            for (const char* name : { "libGLX.so.0", "libGL.so.1" })
                if (!f) if (void* m = dlopen(name, RTLD_NOW | RTLD_NOLOAD)) f = dlsym(m, "glXGetCurrentDrawable");
            if (f) drawn_window = reinterpret_cast<unsigned long (*)()>(f)();
        }

#define AC_XCB(X) X(connect) X(connection_has_error) X(disconnect) X(get_setup) X(setup_roots_iterator) X(intern_atom) X(intern_atom_reply) \
    X(get_property) X(get_property_reply) X(get_property_value) X(get_property_value_length) X(get_geometry) X(get_geometry_reply) \
    X(translate_coordinates) X(translate_coordinates_reply)

        class Screen
        {
        public:
            Window look()
            {
                Window out;
                if (!open()) return out;
                std::vector<unsigned> active = numbers(root_, active_, 1), all = numbers(root_, list_, 1024);
                window_ = 0;
                for (unsigned w : all) if (is_mine(w)) window_ = w;
                if (!window_) return out;
                if (!active.empty() && active[0] != 0) out.active = active[0] == window_;
                xcb_get_geometry_reply_t* g = get_geometry_reply(connection_, get_geometry(connection_, window_), nullptr);
                xcb_translate_coordinates_reply_t* p = translate_coordinates_reply(connection_, translate_coordinates(connection_, window_, root_, 0, 0), nullptr);
                if (g && p)
                {
                    out.known = true;
                    out.x = p->dst_x;
                    out.y = p->dst_y;
                    out.w = g->width;
                    out.h = g->height;
                }
                std::free(g);
                std::free(p);
                return out;
            }

            void close()
            {
                if (connection_) disconnect(connection_);
                connection_ = nullptr;
                window_ = 0;
            }

        private:
            bool open()
            {
                if (connection_ && !connection_has_error(connection_)) return true;
                close();
                if (failed_) return false;
                failed_ = true;
                void* m = dlopen("libxcb.so.1", RTLD_NOW | RTLD_LOCAL);
                if (!m) return false;
                bool ok = true;
#define X(name) ok = (name = reinterpret_cast<decltype(name)>(dlsym(m, "xcb_" #name))) != nullptr && ok;
                AC_XCB(X)
#undef X
                if (!ok) return false;
                int number = 0;
                connection_ = connect(nullptr, &number);
                if (!connection_ || connection_has_error(connection_)) { close(); return false; }
                xcb_screen_iterator_t s = setup_roots_iterator(get_setup(connection_));
                if (!s.data) { close(); return false; }
                root_ = s.data->root;
                active_ = atom("_NET_ACTIVE_WINDOW");
                list_ = atom("_NET_CLIENT_LIST");
                pid_ = atom("_NET_WM_PID");
                failed_ = false;
                return true;
            }
            xcb_atom_t atom(const char* name)
            {
                xcb_intern_atom_reply_t* r = intern_atom_reply(connection_, intern_atom(connection_, 0, std::uint16_t(std::strlen(name)), name), nullptr);
                xcb_atom_t a = r ? r->atom : 0;
                std::free(r);
                return a;
            }
            std::vector<unsigned> numbers(xcb_window_t w, xcb_atom_t property, unsigned most)
            {
                std::vector<unsigned> v;
                xcb_get_property_reply_t* r = get_property_reply(connection_, get_property(connection_, 0, w, property, 0, 0, most), nullptr);
                if (r && r->format == 32)
                {
                    v.resize(std::size_t(get_property_value_length(r)) / 4);
                    if (!v.empty()) std::memcpy(v.data(), get_property_value(r), v.size() * 4);
                }
                std::free(r);
                return v;
            }
            bool is_mine(xcb_window_t w)
            {
                if (w == drawn_window) return true;
                std::vector<unsigned> v = numbers(w, pid_, 1);
                return !v.empty() && v[0] == unsigned(getpid());
            }

#define X(name) decltype(&xcb_##name) name = nullptr;
            AC_XCB(X)
#undef X
            xcb_connection_t* connection_ = nullptr;
            xcb_window_t root_ = 0, window_ = 0;
            xcb_atom_t active_ = 0, list_ = 0, pid_ = 0;
            bool failed_ = false;
        };

        // ---------------------------------------------------------------------------------------------------------------------------------
        // AT-SPI
        // ---------------------------------------------------------------------------------------------------------------------------------

        // Numbers of AT-SPI's own lists (atspi-constants.h)
        enum AtState { kActive = 1, kChecked = 4, kEnabled = 8, kFocusable = 11, kFocused = 12, kSelectable = 22, kSelected = 23, kSensitive = 24, kShowing = 25, kVisible = 30, kCheckable = 41 };
        constexpr unsigned kApplicationRole = 75, kFrameRole = 23;
        struct RoleInfo { unsigned number; const char* name; };
        constexpr RoleInfo kRoles[RoleCount] = { { 29, "label" }, { 83, "heading" }, { 43, "push button" }, { 7, "check box" }, { 44, "radio button" }, { 51, "slider" },
            { 42, "progress bar" }, { 27, "image" }, { 35, "menu item" }, { 37, "page tab" } };

        const char* const kAccessible = "org.a11y.atspi.Accessible";
        const char* const kApplication = "org.a11y.atspi.Application";
        const char* const kComponent = "org.a11y.atspi.Component";
        const char* const kAction = "org.a11y.atspi.Action";
        const char* const kValue = "org.a11y.atspi.Value";
        const char* const kObjectEvent = "org.a11y.atspi.Event.Object";
        const char* const kWindowEvent = "org.a11y.atspi.Event.Window";
        const char* const kProperties = "org.freedesktop.DBus.Properties";
        const char* const kAppPath = "/org/a11y/atspi/accessible/root";
        const char* const kWindowPath = "/org/a11y/atspi/accessible/window";
        const char* const kNullPath = "/org/a11y/atspi/null";
        const std::string kElementPath = "/org/a11y/atspi/accessible/e";
        constexpr int kApp = 0, kFrame = -1, kNothing = -2; // the objects; an element is its own number

        std::string path_of(int object) { return object == kApp ? kAppPath : object == kFrame ? kWindowPath : object == kNothing ? kNullPath : kElementPath + std::to_string(object); }
        int object_of(const char* path)
        {
            if (!path) return kNothing;
            if (!std::strcmp(path, kAppPath)) return kApp;
            if (!std::strcmp(path, kWindowPath)) return kFrame;
            if (std::strncmp(path, kElementPath.c_str(), kElementPath.size()) != 0) return kNothing;
            int id = std::atoi(path + kElementPath.size());
            Element e;
            return id > 0 && get_element(id, e) ? id : kNothing;
        }

        std::string program_name()
        {
            char path[1024];
            ssize_t n = readlink("/proc/self/exe", path, sizeof path - 1);
            std::string s(path, n > 0 ? std::size_t(n) : 0);
            return s.substr(s.rfind('/') + 1);
        }

        bool orca_runs()
        {
            DIR* d = opendir("/proc");
            if (!d) return false;
            bool found = false;
            uid_t me = geteuid();
            while (dirent* e = readdir(d))
            {
                if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
                std::string p = std::string("/proc/") + e->d_name + "/comm";
                std::FILE* f = std::fopen(p.c_str(), "r");
                if (!f) continue;
                char name[32] = "";
                if (std::fgets(name, sizeof name, f) && !std::strcmp(name, "orca\n"))
                {
                    std::string own = std::string("/proc/") + e->d_name;
                    if (access((own + "/cwd").c_str(), F_OK) == 0 || me == 0) found = true; // only this person's
                }
                std::fclose(f);
                if (found) break;
            }
            closedir(d);
            return found;
        }

        class Bus
        {
        public:
            void start()
            {
                std::lock_guard<std::mutex> g(lock_);
                if (thread_.joinable() || !dbus().ok) return;
                quit_ = ready_ = false;
                if (wake_ < 0) wake_ = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
                thread_ = std::thread([this] { run(); });
            }

            void stop()
            {
                {
                    std::lock_guard<std::mutex> g(lock_);
                    if (!thread_.joinable()) return;
                    quit_ = true;
                    wake();
                }
                thread_.join();
                thread_ = std::thread();
                std::lock_guard<std::mutex> g(lock_);
                jobs_.clear();
                structure_waits_ = false;
            }

            void post(std::function<void()> job)
            {
                std::lock_guard<std::mutex> g(lock_);
                if (!thread_.joinable()) return;
                jobs_.push_back(std::move(job));
                wake();
            }

            Settings settings()
            {
                std::unique_lock<std::mutex> g(lock_);
                if (!thread_.joinable()) return {};
                first_.wait_for(g, std::chrono::milliseconds(1500), [this] { return ready_; }); // only the first time
                return settings_;
            }

            void watch(bool on) { watching_ = on; }

            void announce(const std::string& text, bool assertive)
            {
                post([this, text, assertive] {
                    // older readers and libraries only know the text; the politeness is the first number
                    event(kFrame, kObjectEvent, "Announcement", "", assertive ? 2 : 1, 0, "s", [&](Out& v) { v.s(text); });
                });
            }

            void element_changed(int id, Change what)
            {
                if (what == Structure)
                {
                    {
                        std::lock_guard<std::mutex> g(lock_);
                        if (structure_waits_ || !thread_.joinable()) return;
                        structure_waits_ = true;
                    }
                    post([this] { structure(); });
                    return;
                }
                if (what == Place) return;
                post([this, id, what] {
                    Element e;
                    if (!accessibility_ || !get_element(id, e)) return;
                    if (what == Label || (what == Value && !e.ranged)) event(id, kObjectEvent, "PropertyChange", "accessible-name", 0, 0, "s", [&](Out& v) { v.s(name_of(e)); });
                    if (what == Value && e.ranged) event(id, kObjectEvent, "PropertyChange", "accessible-value", 0, 0, "d", [&](Out& v) { v.d(e.now); });
                    if (what != StateChange) return;
                    state(id, "sensitive", e.enabled);
                    state(id, "enabled", e.enabled);
                    if (e.role == CheckBox || e.role == RadioButton) state(id, "checked", e.checked);
                    else state(id, "selected", e.selected);
                });
            }

            void element_focused(int id) { post([this, id] { focus(id); }); }

        private:
            void wake()
            {
                std::uint64_t one = 1;
                ssize_t ignored = write(wake_, &one, sizeof one);
                (void)ignored;
            }

            // --- the thread ---
            void run()
            {
                Clock::time_point look = Clock::now(), settings = look;
                while (true)
                {
                    Clock::time_point now = Clock::now();
                    if (now >= settings)
                    {
                        refresh();
                        settings = Clock::now() + std::chrono::milliseconds(watching_ ? 1000 : 2000);
                    }
                    if (accessibility_ && now >= look)
                    {
                        window_look();
                        look = Clock::now() + std::chrono::milliseconds(250);
                    }
                    pollfd fds[2] = { { wake_, POLLIN, 0 }, { -1, POLLIN, 0 } };
                    if (accessibility_ && !dbus().connection_get_unix_fd(accessibility_, &fds[1].fd)) fds[1].fd = -1;
                    poll(fds, 2, accessibility_ ? 250 : 500);
                    std::uint64_t count;
                    ssize_t ignored = read(wake_, &count, sizeof count);
                    (void)ignored;

                    std::vector<std::function<void()>> jobs;
                    bool quit;
                    {
                        std::lock_guard<std::mutex> g(lock_);
                        jobs.swap(jobs_);
                        quit = quit_;
                    }
                    for (auto& j : jobs) j();
                    if (accessibility_)
                    {
                        dbus().connection_read_write(accessibility_, 0);
                        while (accessibility_ && dbus().connection_dispatch(accessibility_) == kDataRemains) {}
                        dbus().connection_flush(accessibility_);
                        if (!dbus().connection_get_is_connected(accessibility_)) drop(accessibility_);
                    }
                    if (quit) break;
                }
                drop(accessibility_);
                drop(session_);
                screen_.close();
                window_ = {};
                activated_ = false;
                focused_ = 0;
                known_.clear();
                portal_ = true;
                std::lock_guard<std::mutex> g(lock_);
                settings_ = {};
                ready_ = false;
            }

            void drop(DBusConnection*& c)
            {
                if (!c) return;
                dbus().connection_close(c);
                dbus().connection_unref(c);
                c = nullptr;
            }

            // Sends a question and waits for the answer. nullptr when there is none
            template<class F> DBusMessage* ask(DBusConnection* c, const char* who, const char* path, const char* iface, const char* method, F fill, int ms, bool* missing = nullptr)
            {
                DBusMessage* m = dbus().message_new_method_call(who, path, iface, method);
                if (!m) return nullptr;
                Out o(m);
                fill(o);
                DBusError e;
                dbus().error_init(&e);
                DBusMessage* r = dbus().connection_send_with_reply_and_block(c, m, ms, &e);
                if (missing) *missing = !r && e.name && (std::strstr(e.name, "ServiceUnknown") || std::strstr(e.name, "NoReply") || std::strstr(e.name, "Spawn"));
                dbus().error_free(&e);
                dbus().message_unref(m);
                return r;
            }

            double portal(const char* space, const char* key, double fallback)
            {
                if (!portal_) return fallback;
                bool missing = false;
                DBusMessage* r = ask(session_, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.Settings", "Read",
                    [&](Out& o) { o.s(space); o.s(key); }, 1000, &missing);
                if (missing) portal_ = false; // no portal on this desktop: don't wait for it again
                if (!r) return fallback;
                double v = In(r).value(fallback);
                dbus().message_unref(r);
                return v;
            }

            bool status(const char* property)
            {
                DBusMessage* r = ask(session_, "org.a11y.Bus", "/org/a11y/bus", kProperties, "Get", [&](Out& o) { o.s("org.a11y.Status"); o.s(property); }, 1000);
                if (!r) return false;
                bool on = In(r).value(0) != 0;
                dbus().message_unref(r);
                return on;
            }

            void refresh()
            {
                Settings s;
                if (!session_)
                {
                    session_ = dbus().bus_get_private(0, nullptr);
                    if (session_) dbus().connection_set_exit_on_disconnect(session_, 0);
                }
                else if (!dbus().connection_get_is_connected(session_)) drop(session_);
                bool orca = orca_runs();
                bool wanted = orca;
                if (session_)
                {
                    bool reader = status("ScreenReaderEnabled");
                    wanted = reader || orca || status("IsEnabled");
                    s.screen_reader = reader || orca ? On : Off;
                    if (orca) s.reader_name = "Orca";
                    auto state = [](double v) { return v < 0 ? Unknown : v != 0 ? On : Off; };
                    double animations = portal("org.gnome.desktop.interface", "enable-animations", -1), calm = portal("org.freedesktop.appearance", "reduced-motion", -1);
                    s.reduce_motion = animations == 0 || calm == 1 ? On : animations < 0 && calm < 0 ? Unknown : Off;
                    double contrast = portal("org.gnome.desktop.a11y.interface", "high-contrast", -1), more = portal("org.freedesktop.appearance", "contrast", -1);
                    s.high_contrast = contrast == 1 || more == 1 ? On : contrast < 0 && more < 0 ? Unknown : Off;
                    s.color_help = state(portal("org.gnome.desktop.a11y.interface", "show-status-shapes", -1));
                    double scheme = portal("org.freedesktop.appearance", "color-scheme", -1);
                    s.dark_mode = scheme < 0 ? Unknown : scheme == 1 ? On : Off;
                    s.text_scale = portal("org.gnome.desktop.interface", "text-scaling-factor", -1);
                }
                bool different;
                {
                    std::lock_guard<std::mutex> g(lock_);
                    different = !(settings_ == s);
                    settings_ = s;
                    ready_ = true;
                }
                first_.notify_all();
                if (wanted && !accessibility_) join();
                if (different && watching_) settings_changed();
            }

            // Becomes a program that screen readers know
            void join()
            {
                std::string address;
                if (const char* given = std::getenv("AT_SPI_BUS_ADDRESS")) address = given;
                if (address.empty() && session_)
                {
                    DBusMessage* r = ask(session_, "org.a11y.Bus", "/org/a11y/bus", "org.a11y.Bus", "GetAddress", [](Out&) {}, 2000);
                    if (r)
                    {
                        address = In(r).string();
                        dbus().message_unref(r);
                    }
                }
                if (address.empty()) return;
                DBusConnection* c = dbus().connection_open_private(address.c_str(), nullptr);
                if (!c) return;
                dbus().connection_set_exit_on_disconnect(c, 0);
                if (!dbus().bus_register(c, nullptr)) { drop(c); return; }
                dbus().connection_add_filter(c, [](DBusConnection*, DBusMessage* m, void* me) { return static_cast<Bus*>(me)->answer(m); }, this, nullptr);
                accessibility_ = c;
                own_name_ = dbus().bus_get_unique_name(c);
                DBusMessage* r = ask(c, "org.a11y.atspi.Registry", kAppPath, "org.a11y.atspi.Socket", "Embed", [this](Out& o) { reference(o, kApp); }, 2000);
                if (!r) { drop(accessibility_); return; }
                Iter top, in;
                desktop_name_.clear();
                if (dbus().message_iter_init(r, &top) && dbus().message_iter_get_arg_type(&top) == 'r')
                {
                    dbus().message_iter_recurse(&top, &in);
                    const char* p = nullptr;
                    if (dbus().message_iter_get_arg_type(&in) == 's') { dbus().message_iter_get_basic(&in, &p); desktop_name_ = p; }
                    p = nullptr;
                    if (dbus().message_iter_next(&in) && dbus().message_iter_get_arg_type(&in) == 'o') { dbus().message_iter_get_basic(&in, &p); desktop_path_ = p; }
                }
                dbus().message_unref(r);
                known_ = element_ids();
                activated_ = false;
            }

            void window_look()
            {
                Window w = screen_.look();
                bool moved = w.x != window_.x || w.y != window_.y || w.w != window_.w || w.h != window_.h;
                window_ = w;
                if (moved) event(kFrame, kObjectEvent, "BoundsChanged", "", 0, 0, "(iiii)", [&](Out& v) { v.structure([&](Out& r) { r.i(w.x); r.i(w.y); r.i(w.w); r.i(w.h); }); });
                if (w.active == activated_) return;
                activated_ = w.active;
                event(kFrame, kWindowEvent, activated_ ? "Activate" : "Deactivate", "", 0, 0, "s", [&](Out& v) { v.s(program_name()); });
                state(kFrame, "active", activated_);
                if (activated_ && element_get_focus()) focus(element_get_focus());
            }

            void structure()
            {
                {
                    std::lock_guard<std::mutex> g(lock_);
                    structure_waits_ = false;
                }
                if (!accessibility_) return;
                std::vector<int> now = element_ids();
                std::vector<int> old_sorted = known_, now_sorted = now;
                std::sort(old_sorted.begin(), old_sorted.end());
                std::sort(now_sorted.begin(), now_sorted.end());
                for (std::size_t i = known_.size(); i-- > 0;)
                    if (!std::binary_search(now_sorted.begin(), now_sorted.end(), known_[i])) children_changed("remove", int(i), known_[i]);
                for (std::size_t i = 0; i < now.size(); i++)
                    if (!std::binary_search(old_sorted.begin(), old_sorted.end(), now[i])) children_changed("add", int(i), now[i]);
                known_ = std::move(now);
            }
            void children_changed(const char* what, int index, int id)
            {
                event(kFrame, kObjectEvent, "ChildrenChanged", what, index, 0, "(so)", [&](Out& v) { reference(v, id); });
            }

            void focus(int id)
            {
                if (!accessibility_ || !activated_) return;
                if (focused_ && focused_ != id) state(focused_, "focused", false);
                focused_ = id;
                if (id) state(id, "focused", true);
            }

            // --- writing ---
            void reference(Out& o, int object)
            {
                std::string path = path_of(object);
                o.structure([&](Out& r) { r.s(object == kNothing ? "" : own_name_); r.o(path.c_str()); });
            }

            template<class F> void event(int object, const char* iface, const char* member, const char* detail, int a, int b, const char* signature, F fill)
            {
                if (!accessibility_) return;
                DBusMessage* m = dbus().message_new_signal(path_of(object).c_str(), iface, member);
                if (!m) return;
                Out o(m);
                o.s(detail);
                o.i(a);
                o.i(b);
                o.variant(signature, fill);
                o.array("{sv}", [](Out&) {});
                dbus().connection_send(accessibility_, m, nullptr);
                dbus().message_unref(m);
            }
            void state(int object, const char* which, bool on) { event(object, kObjectEvent, "StateChanged", which, on, 0, "i", [](Out& v) { v.i(0); }); }

            // Screen readers on Linux read a value only from sliders and progress bars: elsewhere it goes with the name
            static std::string name_of(const Element& e) { return e.ranged || e.value.empty() ? e.label : e.label + ", " + e.value; }

            // --- answering ---
            int answer(DBusMessage* m)
            {
                if (dbus().message_get_type(m) != kMethodCall) return kNotYet;
                const char* p = dbus().message_get_path(m);
                const char* i = dbus().message_get_interface(m);
                const char* f = dbus().message_get_member(m);
                if (!p || !f || std::strncmp(p, "/org/a11y/atspi/", 16) != 0) return kNotYet;
                std::string path = p, iface = i ? i : "", member = f;
                if (iface == "org.freedesktop.DBus.Peer") return kNotYet;
                DBusMessage* r = dbus().message_new_method_return(m);
                if (!r) return kNotYet;
                In in(m);
                Out out(r);
                bool ok = false;
                int object = object_of(p);
                if (path == "/org/a11y/atspi/cache")
                {
                    ok = member == "GetItems"; // nothing to know in advance
                    if (ok) out.array("((so)(so)(so)iiassusau)", [](Out&) {});
                }
                else if (object != kNothing)
                {
                    if (iface == kProperties) ok = properties(object, member, in, out);
                    else if (iface == kAccessible) ok = accessible(object, member, in, out);
                    else if (iface == kComponent && object != kApp) ok = component(object, member, in, out);
                    else if (iface == kAction && object > 0) ok = action(object, member, in, out);
                    else if (iface == kApplication && object == kApp && member == "GetLocale") { ok = true; out.s("en"); }
                }
                if (!ok)
                {
                    dbus().message_unref(r);
                    r = dbus().message_new_error(m, object == kNothing ? "org.freedesktop.DBus.Error.UnknownObject" : "org.freedesktop.DBus.Error.UnknownMethod", "Not here");
                    if (!r) return kNotYet;
                }
                dbus().connection_send(accessibility_, r, nullptr);
                dbus().message_unref(r);
                return kHandled;
            }

            std::vector<int> children(int object) { return object == kApp ? std::vector<int>{ kFrame } : object == kFrame ? element_ids() : std::vector<int>(); }

            std::vector<std::string> interfaces(int object)
            {
                if (object == kApp) return { kAccessible, kApplication };
                std::vector<std::string> v = { kAccessible, kComponent };
                Element e;
                if (object > 0 && get_element(object, e))
                {
                    if (e.can_activate() || e.role == Slider) v.push_back(kAction);
                    if (e.ranged) v.push_back(kValue);
                }
                return v;
            }

            bool accessible(int object, const std::string& f, In& in, Out& out)
            {
                Element e;
                if (object > 0 && !get_element(object, e)) return false;
                if (f == "GetChildAtIndex")
                {
                    std::vector<int> c = children(object);
                    int i = in.integer();
                    reference(out, i >= 0 && i < int(c.size()) ? c[std::size_t(i)] : kNothing);
                }
                else if (f == "GetChildren")
                {
                    std::vector<int> c = children(object);
                    out.array("(so)", [&](Out& a) { for (int id : c) reference(a, id); });
                }
                else if (f == "GetIndexInParent")
                {
                    int at = object > 0 ? -1 : 0;
                    if (object > 0)
                    {
                        std::vector<int> c = element_ids();
                        auto it = std::find(c.begin(), c.end(), object);
                        if (it != c.end()) at = int(it - c.begin());
                    }
                    out.i(at);
                }
                else if (f == "GetRelationSet") out.array("(ua(so))", [](Out&) {});
                else if (f == "GetRole") out.u(object == kApp ? kApplicationRole : object == kFrame ? kFrameRole : kRoles[e.role].number);
                else if (f == "GetRoleName" || f == "GetLocalizedRoleName") out.s(object == kApp ? "application" : object == kFrame ? "frame" : kRoles[e.role].name);
                else if (f == "GetState")
                {
                    std::uint64_t s = 0;
                    auto set = [&s](AtState n, bool on = true) { if (on) s |= std::uint64_t(1) << n; };
                    set(kShowing, object != kApp);
                    set(kVisible, object != kApp);
                    set(kEnabled, object <= 0 || e.enabled);
                    set(kSensitive, object <= 0 || e.enabled);
                    if (object == kFrame) set(kActive, activated_);
                    if (object > 0)
                    {
                        set(kFocusable);
                        set(kFocused, activated_ && element_get_focus() == object);
                        set(kCheckable, e.role == CheckBox || e.role == RadioButton);
                        set(kChecked, e.checked);
                        set(kSelectable, e.role == Tab || e.role == MenuItem);
                        set(kSelected, e.selected);
                    }
                    out.array("u", [&](Out& a) { a.u(unsigned(s)); a.u(unsigned(s >> 32)); });
                }
                else if (f == "GetAttributes")
                {
                    std::vector<std::pair<std::string, std::string>> all = { { "toolkit", "GameMaker" } };
                    if (e.role == Heading && object > 0) all.push_back({ "level", "1" });
                    if (object > 0 && e.ranged && !e.value.empty()) all.push_back({ "valuetext", e.value });
                    out.array("{ss}", [&](Out& a) { for (auto& p : all) a.box('e', nullptr, [&](Out& pair) { pair.s(p.first); pair.s(p.second); }); });
                }
                else if (f == "GetApplication") reference(out, kApp);
                else if (f == "GetInterfaces")
                {
                    std::vector<std::string> v = interfaces(object);
                    out.array("s", [&](Out& a) { for (auto& s : v) a.s(s); });
                }
                else return false;
                return true;
            }

            // Where it is: on the screen (0), or on the window (1, and 2: on its parent, which is the window)
            void extents(int object, unsigned relative, int r[4])
            {
                r[0] = relative == 0 ? window_.x : 0;
                r[1] = relative == 0 ? window_.y : 0;
                r[2] = window_.w;
                r[3] = window_.h;
                Element e;
                if (object <= 0 || !get_element(object, e)) return;
                if (!e.placed) { r[2] = r[3] = 0; return; }
                Rect p = place(e, window_.w, window_.h);
                r[0] += int(std::lround(p.x));
                r[1] += int(std::lround(p.y));
                r[2] = int(std::lround(p.w));
                r[3] = int(std::lround(p.h));
            }

            bool component(int object, const std::string& f, In& in, Out& out)
            {
                int r[4];
                if (f == "GetExtents")
                {
                    extents(object, unsigned(in.integer()), r);
                    out.structure([&](Out& o) { for (int v : r) o.i(v); });
                }
                else if (f == "GetPosition") { extents(object, unsigned(in.integer()), r); out.i(r[0]); out.i(r[1]); }
                else if (f == "GetSize") { extents(object, 1, r); out.i(r[2]); out.i(r[3]); }
                else if (f == "Contains" || f == "GetAccessibleAtPoint")
                {
                    int x = in.integer(), y = in.integer();
                    unsigned relative = unsigned(in.integer());
                    extents(object, relative, r);
                    bool inside = x >= r[0] && y >= r[1] && x < r[0] + r[2] && y < r[1] + r[3];
                    if (f == "Contains") { out.b(inside); return true; }
                    int hit = object == kFrame ? element_at(x - r[0], y - r[1], window_.w, window_.h) : 0;
                    reference(out, hit ? hit : inside ? object : kNothing);
                }
                else if (f == "GetLayer") out.u(object == kFrame ? 7 : 3); // window, widget
                else if (f == "GetMDIZOrder") out.n(-1);
                else if (f == "GetAlpha") out.d(1);
                else if (f == "GrabFocus")
                {
                    bool ok = object > 0 && (element_get_focus() == object || reader_action(object, Focus));
                    if (ok) focus(object);
                    out.b(ok);
                }
                else if (f == "ScrollTo" || f == "ScrollToPoint" || f == "SetExtents" || f == "SetPosition" || f == "SetSize") out.b(false);
                else return false;
                return true;
            }

            bool action(int object, const std::string& f, In& in, Out& out)
            {
                Element e;
                if (!get_element(object, e)) return false;
                struct Act { const char* name; const char* title; int action; };
                std::vector<Act> all;
                if (e.can_activate()) all = { { "click", "Click", Activate } };
                if (e.role == Slider) all = { { "increment", "Increase", Increment }, { "decrement", "Decrease", Decrement } };
                if (f == "GetActions")
                {
                    out.array("(sss)", [&](Out& a) { for (auto& each : all) a.structure([&](Out& r) { r.s(each.title); r.s(""); r.s(""); }); });
                    return true;
                }
                int i = in.integer();
                bool there = i >= 0 && i < int(all.size());
                if (f == "GetName") out.s(there ? all[std::size_t(i)].name : "");
                else if (f == "GetLocalizedName") out.s(there ? all[std::size_t(i)].title : "");
                else if (f == "GetDescription" || f == "GetKeyBinding") out.s("");
                else if (f == "DoAction") out.b(there && reader_action(object, all[std::size_t(i)].action));
                else return false;
                return true;
            }

            // One property as a variant
            bool property(int object, const std::string& iface, const std::string& name, Out& out)
            {
                Element e;
                if (object > 0 && !get_element(object, e)) return false;
                auto text = [&](const std::string& t) { out.variant("s", [&](Out& v) { v.s(t); }); };
                auto real = [&](double d) { out.variant("d", [&](Out& v) { v.d(d); }); };
                auto whole = [&](int n) { out.variant("i", [&](Out& v) { v.i(n); }); };
                if (iface == kAccessible)
                {
                    if (name == "Name") text(object > 0 ? name_of(e) : program_name());
                    else if (name == "Description" || name == "HelpText") text(object > 0 ? e.hint : "");
                    else if (name == "Locale") text("");
                    else if (name == "AccessibleId") text(object > 0 ? "gm" + std::to_string(object) : "");
                    else if (name == "ChildCount") whole(int(children(object).size()));
                    else if (name == "Parent")
                        out.variant("(so)", [&](Out& v) {
                            if (object != kApp) { reference(v, object == kFrame ? kApp : kFrame); return; }
                            v.structure([&](Out& r) { r.s(desktop_name_); r.o(desktop_name_.empty() ? kNullPath : desktop_path_.c_str()); });
                        });
                    else return false;
                    return true;
                }
                if (iface == kApplication && object == kApp)
                {
                    if (name == "ToolkitName") text("GameMaker");
                    else if (name == "Version" || name == "ToolkitVersion") text(version());
                    else if (name == "AtspiVersion") text("2.1");
                    else if (name == "Id") whole(application_id_);
                    else return false;
                    return true;
                }
                if (iface == kAction && object > 0 && name == "NActions") { whole(e.role == Slider ? 2 : e.can_activate() ? 1 : 0); return true; }
                if (iface == kValue && object > 0 && e.ranged)
                {
                    if (name == "MinimumValue") real(e.minimum);
                    else if (name == "MaximumValue") real(e.maximum);
                    else if (name == "MinimumIncrement") real(0);
                    else if (name == "CurrentValue") real(e.now);
                    else if (name == "Text") text(e.value);
                    else return false;
                    return true;
                }
                return false;
            }

            bool properties(int object, const std::string& f, In& in, Out& out)
            {
                std::string iface = in.string();
                if (f == "GetAll")
                {
                    std::vector<const char*> names;
                    if (iface == kAccessible) names = { "Name", "Description", "Locale", "AccessibleId", "ChildCount", "Parent" };
                    if (iface == kApplication) names = { "ToolkitName", "Version", "AtspiVersion", "Id" };
                    if (iface == kValue) names = { "MinimumValue", "MaximumValue", "MinimumIncrement", "CurrentValue", "Text" };
                    if (iface == kAction) names = { "NActions" };
                    std::vector<std::string> has = interfaces(object);
                    if (std::find(has.begin(), has.end(), iface) == has.end()) return false;
                    out.array("{sv}", [&](Out& a) { for (const char* n : names) a.box('e', nullptr, [&](Out& pair) { pair.s(n); property(object, iface, n, pair); }); });
                    return true;
                }
                std::string name = in.string();
                if (f == "Get") return property(object, iface, name, out);
                if (f != "Set") return false;
                if (iface == kApplication && name == "Id") { application_id_ = int(in.value(0)); return true; }
                Element e;
                if (iface != kValue || name != "CurrentValue" || object <= 0 || !get_element(object, e)) return false;
                double v = in.value(e.now);
                if (v != e.now) reader_action(object, v > e.now ? Increment : Decrement);
                return true;
            }

            std::mutex lock_;
            std::condition_variable first_;
            std::thread thread_;
            int wake_ = -1;
            std::vector<std::function<void()>> jobs_;
            bool quit_ = false, ready_ = false, structure_waits_ = false;
            Settings settings_;
            std::atomic<bool> watching_{ false };
            // only on the thread
            DBusConnection *session_ = nullptr, *accessibility_ = nullptr;
            std::string own_name_, desktop_name_, desktop_path_;
            Screen screen_;
            Window window_;
            bool activated_ = false, portal_ = true;
            int focused_ = 0, application_id_ = 0;
            std::vector<int> known_;
        };
        Bus& bus() { static Bus* b = new Bus; return *b; } // never destroyed: the program's last moments are no place to wait for a thread

        // ---------------------------------------------------------------------------------------------------------------------------------
        // speech-dispatcher
        // ---------------------------------------------------------------------------------------------------------------------------------

        // The public start of libspeechd's SPDConnection (libspeechd.h): the functions it calls
        struct SPDConnection { void (*begin)(std::size_t, std::size_t, int); void (*end)(std::size_t, std::size_t, int); void (*cancel)(std::size_t, std::size_t, int); };
        struct SPDVoice { char* name; char* language; char* variant; };
        constexpr int kSpdBegin = 1, kSpdEnd = 2, kSpdCancel = 8, kSpdText = 3, kSpdThreaded = 1;

        class Speech
        {
        public:
            void post(std::function<void()> job)
            {
                std::lock_guard<std::mutex> g(lock_);
                if (!thread_.joinable())
                {
                    quit_ = false;
                    thread_ = std::thread([this] { run(); });
                }
                jobs_.push_back(std::move(job));
                wake_.notify_all();
            }

            void stop()
            {
                {
                    std::lock_guard<std::mutex> g(lock_);
                    if (!thread_.joinable()) return;
                    quit_ = true;
                    wake_.notify_all();
                }
                thread_.join();
                thread_ = std::thread();
            }

            void speak(const Utterance& u)
            {
                if (!open()) { speech_event(u.id, SpeechFailed); return; }
                std::string t = u.text;
                std::replace(t.begin(), t.end(), '\0', ' ');
                if (u.voice != voice_)
                {
                    if (!voice_.empty() && u.voice.empty()) { close(); if (!open()) { speech_event(u.id, SpeechFailed); return; } } // back to the player's own voice
                    else if (!u.voice.empty()) set_voice(connection_, u.voice.c_str());
                    voice_ = u.voice;
                }
                // -100 to 100. Its usual voice (espeak-ng) speaks at half the speed at -100 and at 2.8 times at 100
                set_rate(connection_, std::clamp(int(std::lround(u.rate < 1 ? (u.rate - 1) * 200 : (u.rate - 1) / 1.8 * 100)), -100, 100));
                set_pitch(connection_, std::clamp(int(std::lround(100 * std::log2(u.pitch))), -100, 100));
                set_volume(connection_, std::clamp(int(std::lround(u.volume * 100 - 100)), -100, 0));
                message_ = say(connection_, kSpdText, t.c_str());
                if (message_ < 0)
                {
                    close(); // the service may have ended: the next text starts it again
                    speech_event(u.id, SpeechFailed);
                    return;
                }
                utterance_ = u.id;
                begun_ = false;
                deadline_ = Clock::now() + std::chrono::seconds(10);
            }

            void silence()
            {
                utterance_ = 0;
                message_ = -1;
                if (connection_) cancel(connection_);
            }

            void list(const VoicesCallback& callback)
            {
                std::vector<Voice> found;
                if (open())
                {
                    SPDVoice** all = list_voices(connection_);
                    for (int i = 0; all && all[i]; i++)
                    {
                        Voice v;
                        v.id = v.name = all[i]->name ? all[i]->name : "";
                        v.language = all[i]->language ? all[i]->language : "";
                        // eSpeak lists each language again for every variant ("English+Adam"): over 10000 voices
                        if (!v.id.empty() && v.id.find('+') == std::string::npos) found.push_back(v);
                    }
                    if (all && free_voices) free_voices(all);
                }
                callback(!found.empty(), found);
            }

        private:
            bool load()
            {
                if (loaded_) return works_;
                loaded_ = true;
                void* m = dlopen("libspeechd.so.2", RTLD_NOW | RTLD_LOCAL);
                if (!m) return false;
                works_ = true;
                auto get = [&](auto& f, const char* name) { f = reinterpret_cast<std::remove_reference_t<decltype(f)>>(dlsym(m, name)); if (!f) works_ = false; };
                get(open2, "spd_open2");
                get(close_, "spd_close");
                get(say, "spd_say");
                get(cancel, "spd_cancel");
                get(set_notification, "spd_set_notification_on");
                get(set_rate, "spd_set_voice_rate");
                get(set_pitch, "spd_set_voice_pitch");
                get(set_volume, "spd_set_volume");
                get(set_voice, "spd_set_synthesis_voice");
                get(list_voices, "spd_list_synthesis_voices");
                free_voices = reinterpret_cast<decltype(free_voices)>(dlsym(m, "free_spd_voices"));
                return works_;
            }

            bool open()
            {
                if (connection_) return true;
                if (!load()) return false;
                char* error = nullptr;
                connection_ = open2("game", "accessibility", nullptr, kSpdThreaded, nullptr, 1, &error);
                std::free(error);
                if (!connection_) return false;
                // on the library's thread, which must not wait for ours: it also brings the answers to our own calls
                connection_->begin = [](std::size_t id, std::size_t, int) { heard(id, Started); };
                connection_->end = [](std::size_t id, std::size_t, int) { heard(id, Finished); };
                connection_->cancel = [](std::size_t id, std::size_t, int) { heard(id, Stopped); };
                for (int n : { kSpdBegin, kSpdEnd, kSpdCancel }) set_notification(connection_, n);
                return true;
            }

            void close()
            {
                if (connection_) close_(connection_);
                connection_ = nullptr;
                voice_.clear();
            }

            static void heard(std::size_t id, int event);

            void happened(std::size_t id, int event)
            {
                if (utterance_ == 0 || long(id) != message_) return;
                int u = utterance_;
                if (event == Started) begun_ = true;
                else { utterance_ = 0; message_ = -1; }
                speech_event(u, event);
            }

            void run()
            {
                for (;;)
                {
                    std::function<void()> job;
                    bool quit;
                    {
                        std::unique_lock<std::mutex> g(lock_);
                        wake_.wait_for(g, std::chrono::seconds(utterance_ ? 1 : 3600), [this] { return quit_ || !jobs_.empty(); });
                        quit = quit_;
                        if (!jobs_.empty())
                        {
                            job = std::move(jobs_.front());
                            jobs_.erase(jobs_.begin());
                        }
                    }
                    if (job) job();
                    else if (quit) break;
                    if (utterance_ && !begun_ && Clock::now() > deadline_) // no sound device, or a service that is stuck
                    {
                        int u = utterance_;
                        silence();
                        speech_event(u, SpeechFailed);
                    }
                }
                silence();
                close();
            }

            std::mutex lock_;
            std::condition_variable wake_;
            std::thread thread_;
            std::vector<std::function<void()>> jobs_;
            bool quit_ = false;
            // only on the thread
            bool loaded_ = false, works_ = false, begun_ = false;
            SPDConnection* connection_ = nullptr;
            int message_ = -1, utterance_ = 0;
            Clock::time_point deadline_;
            std::string voice_;
            SPDConnection* (*open2)(const char*, const char*, const char*, int, const void*, int, char**) = nullptr;
            void (*close_)(SPDConnection*) = nullptr;
            int (*say)(SPDConnection*, int, const char*) = nullptr;
            int (*cancel)(SPDConnection*) = nullptr;
            int (*set_notification)(SPDConnection*, int) = nullptr;
            int (*set_rate)(SPDConnection*, int) = nullptr;
            int (*set_pitch)(SPDConnection*, int) = nullptr;
            int (*set_volume)(SPDConnection*, int) = nullptr;
            int (*set_voice)(SPDConnection*, const char*) = nullptr;
            SPDVoice** (*list_voices)(SPDConnection*) = nullptr;
            void (*free_voices)(SPDVoice**) = nullptr;
        };
        Speech& speech() { static Speech* s = new Speech; return *s; }
        void Speech::heard(std::size_t id, int event) { speech().post([id, event] { speech().happened(id, event); }); }
    }

    namespace platform
    {
        const char* name() { return "Linux"; }
        void start()
        {
            look_for_window();
            bus().start();
        }
        void stop()
        {
            speech().stop();
            bus().stop();
        }

        int reader(std::string& name)
        {
            Settings s = bus().settings();
            name = s.reader_name;
            return s.screen_reader;
        }

        int announce(const std::string& text, bool assertive)
        {
            std::string who;
            int on = reader(who);
            bus().announce(text, assertive);
            return on == On ? Ok : NoScreenReader;
        }
        int announce_stop() { return Unsupported; }

        Settings settings() { return bus().settings(); }
        void watch(bool on) { bus().watch(on); }

        void voices(VoicesCallback callback) { speech().post([callback] { speech().list(callback); }); }
        bool speak(const Utterance& u) { speech().post([u] { speech().speak(u); }); return true; }
        void speak_stop() { speech().post([] { speech().silence(); }); }
        // speech-dispatcher pauses at the end of a sentence at best, and most of its voices not at all
        int speak_pause() { return Unsupported; }
        int speak_resume() { return Unsupported; }

        void element_changed(int id, Change what) { bus().element_changed(id, what); }
        void element_focused(int id) { bus().element_focused(id); }
    }
}
#endif
