// Windows: UI Automation for announcements and elements (Narrator, NVDA, JAWS...), SAPI for speech.
//
// The game's window gets a UI Automation provider: the window procedure is replaced and answers WM_GETOBJECT. UI Automation asks from its own
// threads, so the providers keep only an element's number and read the rest from the core. Events are raised from the window's thread with no
// lock held, because UI Automation may ask back while it handles them.
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <ole2.h>
#include <uiautomation.h>
#include <sapi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cwchar>
#include <memory>
#include <mutex>
#include <thread>

#include "../core/ac_core.h"

namespace ac
{
    namespace
    {
        std::wstring wide(std::string_view t)
        {
            std::u16string u = to_utf16(t);
            return std::wstring(u.begin(), u.end());
        }
        std::string narrow(const wchar_t* t) { return t ? from_utf16(reinterpret_cast<const char16_t*>(t), std::wcslen(t)) : std::string(); }

        template<class T> struct Com // the smallest useful smart pointer for COM
        {
            T* p = nullptr;
            Com() = default;
            Com(const Com&) = delete;
            Com& operator=(const Com&) = delete;
            ~Com() { reset(); }
            void reset() { if (p) p->Release(); p = nullptr; }
            T* operator->() const { return p; }
            explicit operator bool() const { return p != nullptr; }
            T** out() { reset(); return &p; }
        };

        // ---------------------------------------------------------------------------------------------------------------------------------
        // Window
        // ---------------------------------------------------------------------------------------------------------------------------------

        std::atomic<HWND> window{ nullptr };
        WNDPROC old_proc = nullptr;
        UINT flush_message = 0;

        // What has to be told to UI Automation, once, when the window's thread gets to it
        std::mutex told_lock;
        bool flush_posted = false, structure_dirty = false, focus_dirty = false;
        std::vector<std::pair<int, int>> property_changes; // element, Change

        LRESULT CALLBACK window_proc(HWND w, UINT message, WPARAM wp, LPARAM lp);

        BOOL CALLBACK pick_window(HWND w, LPARAM into)
        {
            wchar_t name[64] = L"";
            GetClassNameW(w, name, 64);
            if (std::wcsncmp(name, L"YYGameMaker", 11) != 0) return TRUE;
            *reinterpret_cast<HWND*>(into) = w;
            return FALSE;
        }

        BOOL CALLBACK pick_visible(HWND w, LPARAM into)
        {
            if (!IsWindowVisible(w) || GetWindow(w, GW_OWNER)) return TRUE;
            *reinterpret_cast<HWND*>(into) = w;
            return FALSE;
        }

        // The game's window, with our window procedure in it. Only on the game's thread; other threads get what is known
        HWND hook_window()
        {
            HWND w = window;
            if (w && IsWindow(w)) return w;
            w = nullptr;
            EnumThreadWindows(GetCurrentThreadId(), pick_window, reinterpret_cast<LPARAM>(&w));
            if (!w) EnumThreadWindows(GetCurrentThreadId(), pick_visible, reinterpret_cast<LPARAM>(&w));
            if (!w) return nullptr;
            // the window procedure lives in this DLL: it must stay loaded as long as the window
            HMODULE self;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&window_proc), &self);
            flush_message = RegisterWindowMessageW(L"GMAccessibility.Flush");
            window = w;
            old_proc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&window_proc)));
            return w;
        }

        void ask_flush()
        {
            HWND w = window;
            if (w) PostMessageW(w, flush_message, 0, 0);
        }

        // ---------------------------------------------------------------------------------------------------------------------------------
        // UI Automation providers
        // ---------------------------------------------------------------------------------------------------------------------------------

        SAFEARRAY* runtime_id(int id)
        {
            int parts[2] = { UiaAppendRuntimeId, id };
            SAFEARRAY* a = SafeArrayCreateVector(VT_I4, 0, 2);
            for (LONG i = 0; a && i < 2; i++) SafeArrayPutElement(a, &i, &parts[i]);
            return a;
        }

        void set_text(VARIANT* v, const std::string& t)
        {
            v->vt = VT_BSTR;
            v->bstrVal = SysAllocString(wide(t).c_str());
        }
        void set_int(VARIANT* v, int n) { v->vt = VT_I4; v->lVal = n; }
        void set_bool(VARIANT* v, bool b) { v->vt = VT_BOOL; v->boolVal = b ? VARIANT_TRUE : VARIANT_FALSE; }

        CONTROLTYPEID control_type(int role)
        {
            switch (role)
            {
                case Button: return UIA_ButtonControlTypeId;
                case CheckBox: return UIA_CheckBoxControlTypeId;
                case RadioButton: return UIA_RadioButtonControlTypeId;
                case Slider: return UIA_SliderControlTypeId;
                case ProgressBar: return UIA_ProgressBarControlTypeId;
                case Image: return UIA_ImageControlTypeId;
                case MenuItem: return UIA_MenuItemControlTypeId;
                case Tab: return UIA_TabItemControlTypeId;
                default: return UIA_TextControlTypeId;
            }
        }

        IRawElementProviderFragmentRoot* root();
        IRawElementProviderFragment* item(int id);

        class Item final : public IRawElementProviderSimple, public IRawElementProviderFragment, public IInvokeProvider, public IToggleProvider,
                           public ISelectionItemProvider, public IRangeValueProvider, public IValueProvider
        {
        public:
            explicit Item(int id) : id_(id) {}
            virtual ~Item() = default;

            // IUnknown
            IFACEMETHODIMP_(ULONG) AddRef() override { return ++count_; }
            IFACEMETHODIMP_(ULONG) Release() override
            {
                ULONG n = --count_;
                if (n == 0) delete this;
                return n;
            }
            IFACEMETHODIMP QueryInterface(REFIID iid, void** out) override
            {
                if (!out) return E_POINTER;
                *out = nullptr;
                if (iid == __uuidof(IUnknown) || iid == __uuidof(IRawElementProviderSimple)) *out = static_cast<IRawElementProviderSimple*>(this);
                else if (iid == __uuidof(IRawElementProviderFragment)) *out = static_cast<IRawElementProviderFragment*>(this);
                else if (iid == __uuidof(IInvokeProvider)) *out = static_cast<IInvokeProvider*>(this);
                else if (iid == __uuidof(IToggleProvider)) *out = static_cast<IToggleProvider*>(this);
                else if (iid == __uuidof(ISelectionItemProvider)) *out = static_cast<ISelectionItemProvider*>(this);
                else if (iid == __uuidof(IRangeValueProvider)) *out = static_cast<IRangeValueProvider*>(this);
                else if (iid == __uuidof(IValueProvider)) *out = static_cast<IValueProvider*>(this);
                else return E_NOINTERFACE;
                AddRef();
                return S_OK;
            }

            // IRawElementProviderSimple
            IFACEMETHODIMP get_ProviderOptions(ProviderOptions* out) override { *out = ProviderOptions_ServerSideProvider; return S_OK; }
            IFACEMETHODIMP get_HostRawElementProvider(IRawElementProviderSimple** out) override { *out = nullptr; return S_OK; }
            IFACEMETHODIMP GetPatternProvider(PATTERNID pattern, IUnknown** out) override
            {
                *out = nullptr;
                Element e;
                if (!get_element(id_, e)) return UIA_E_ELEMENTNOTAVAILABLE;
                bool range = e.role == Slider || e.role == ProgressBar;
                bool has = false;
                switch (pattern)
                {
                    case UIA_InvokePatternId: has = e.role == Button || e.role == MenuItem; if (has) *out = static_cast<IInvokeProvider*>(this); break;
                    case UIA_TogglePatternId: has = e.role == CheckBox; if (has) *out = static_cast<IToggleProvider*>(this); break;
                    case UIA_SelectionItemPatternId:
                        has = e.role == RadioButton || e.role == Tab || (e.role == MenuItem && e.selected);
                        if (has) *out = static_cast<ISelectionItemProvider*>(this);
                        break;
                    case UIA_RangeValuePatternId: has = range && e.ranged; if (has) *out = static_cast<IRangeValueProvider*>(this); break;
                    case UIA_ValuePatternId: has = !e.value_text().empty(); if (has) *out = static_cast<IValueProvider*>(this); break;
                    default: break;
                }
                if (has) AddRef();
                return S_OK;
            }
            IFACEMETHODIMP GetPropertyValue(PROPERTYID property, VARIANT* v) override
            {
                VariantInit(v);
                Element e;
                if (!get_element(id_, e)) return UIA_E_ELEMENTNOTAVAILABLE;
                switch (property)
                {
                    case UIA_ControlTypePropertyId: set_int(v, control_type(e.role)); break;
                    case UIA_NamePropertyId: set_text(v, e.label); break;
                    case UIA_HelpTextPropertyId: set_text(v, e.hint); break;
                    case UIA_FullDescriptionPropertyId: if (!e.hint.empty()) set_text(v, e.hint); break;
                    case UIA_IsEnabledPropertyId: set_bool(v, e.enabled); break;
                    case UIA_IsKeyboardFocusablePropertyId: set_bool(v, true); break;
                    case UIA_HasKeyboardFocusPropertyId: set_bool(v, element_get_focus() == id_ && GetForegroundWindow() == window); break;
                    case UIA_IsControlElementPropertyId:
                    case UIA_IsContentElementPropertyId: set_bool(v, true); break;
                    case UIA_IsOffscreenPropertyId: set_bool(v, false); break;
                    case UIA_AutomationIdPropertyId: set_text(v, "gm" + std::to_string(id_)); break;
                    case UIA_FrameworkIdPropertyId: set_text(v, "GameMaker"); break;
                    case UIA_HeadingLevelPropertyId: if (e.role == Heading) set_int(v, HeadingLevel1); break;
                    default: break;
                }
                return S_OK;
            }

            // IRawElementProviderFragment
            IFACEMETHODIMP Navigate(NavigateDirection direction, IRawElementProviderFragment** out) override
            {
                *out = nullptr;
                if (direction == NavigateDirection_Parent) return root()->QueryInterface(__uuidof(IRawElementProviderFragment), reinterpret_cast<void**>(out));
                std::vector<int> ids = element_ids();
                auto at = std::find(ids.begin(), ids.end(), id_);
                if (at == ids.end()) return UIA_E_ELEMENTNOTAVAILABLE;
                if (direction == NavigateDirection_NextSibling && at + 1 != ids.end()) *out = item(*(at + 1));
                if (direction == NavigateDirection_PreviousSibling && at != ids.begin()) *out = item(*(at - 1));
                return S_OK;
            }
            IFACEMETHODIMP GetRuntimeId(SAFEARRAY** out) override { *out = runtime_id(id_); return *out ? S_OK : E_OUTOFMEMORY; }
            IFACEMETHODIMP get_BoundingRectangle(UiaRect* out) override
            {
                *out = {};
                Element e;
                if (!get_element(id_, e)) return UIA_E_ELEMENTNOTAVAILABLE;
                HWND w = window;
                RECT r = {};
                POINT zero = {};
                if (!w || !e.placed || !GetClientRect(w, &r) || !ClientToScreen(w, &zero)) return S_OK;
                Rect p = place(e, r.right, r.bottom);
                *out = { p.x + zero.x, p.y + zero.y, p.w, p.h };
                return S_OK;
            }
            IFACEMETHODIMP GetEmbeddedFragmentRoots(SAFEARRAY** out) override { *out = nullptr; return S_OK; }
            IFACEMETHODIMP SetFocus() override
            {
                int before = element_get_focus();
                if (!reader_action(id_, Focus)) return UIA_E_ELEMENTNOTAVAILABLE;
                if (before != id_) platform::element_focused(id_);
                return S_OK;
            }
            IFACEMETHODIMP get_FragmentRoot(IRawElementProviderFragmentRoot** out) override { *out = root(); (*out)->AddRef(); return S_OK; }

            // Patterns
            HRESULT act(int action)
            {
                Element e;
                if (!get_element(id_, e)) return UIA_E_ELEMENTNOTAVAILABLE;
                if (!e.enabled) return UIA_E_ELEMENTNOTENABLED;
                return reader_action(id_, action) ? S_OK : UIA_E_INVALIDOPERATION;
            }
            IFACEMETHODIMP Invoke() override { return act(Activate); }
            IFACEMETHODIMP Toggle() override { return act(Activate); }
            IFACEMETHODIMP get_ToggleState(ToggleState* out) override { Element e; get_element(id_, e); *out = e.checked ? ToggleState_On : ToggleState_Off; return S_OK; }
            IFACEMETHODIMP Select() override { return act(Activate); }
            IFACEMETHODIMP AddToSelection() override { return act(Activate); }
            IFACEMETHODIMP RemoveFromSelection() override { return UIA_E_INVALIDOPERATION; }
            IFACEMETHODIMP get_IsSelected(BOOL* out) override { Element e; get_element(id_, e); *out = e.role == RadioButton ? e.checked : e.selected; return S_OK; }
            IFACEMETHODIMP get_SelectionContainer(IRawElementProviderSimple** out) override { *out = nullptr; return S_OK; }

            // RangeValue and Value both have SetValue and IsReadOnly
            IFACEMETHODIMP SetValue(double to) override
            {
                Element e;
                if (!get_element(id_, e)) return UIA_E_ELEMENTNOTAVAILABLE;
                if (std::abs(to - e.now) < 1e-9) return S_OK;
                return act(to > e.now ? Increment : Decrement);
            }
            IFACEMETHODIMP SetValue(LPCWSTR) override { return UIA_E_INVALIDOPERATION; }
            IFACEMETHODIMP get_Value(double* out) override { Element e; get_element(id_, e); *out = e.now; return S_OK; }
            IFACEMETHODIMP get_Value(BSTR* out) override { Element e; get_element(id_, e); *out = SysAllocString(wide(e.value_text()).c_str()); return S_OK; }
            IFACEMETHODIMP get_IsReadOnly(BOOL* out) override { Element e; get_element(id_, e); *out = e.role != Slider; return S_OK; }
            IFACEMETHODIMP get_Maximum(double* out) override { Element e; get_element(id_, e); *out = e.maximum; return S_OK; }
            IFACEMETHODIMP get_Minimum(double* out) override { Element e; get_element(id_, e); *out = e.minimum; return S_OK; }
            IFACEMETHODIMP get_LargeChange(double* out) override { Element e; get_element(id_, e); *out = (e.maximum - e.minimum) / 10; return S_OK; }
            IFACEMETHODIMP get_SmallChange(double* out) override { Element e; get_element(id_, e); *out = (e.maximum - e.minimum) / 100; return S_OK; }

        private:
            std::atomic<ULONG> count_{ 1 };
            int id_;
        };

        IRawElementProviderFragment* item(int id) { return static_cast<IRawElementProviderFragment*>(new Item(id)); }

        // The game's window. Lives as long as the program
        class Root final : public IRawElementProviderSimple, public IRawElementProviderFragment, public IRawElementProviderFragmentRoot
        {
        public:
            virtual ~Root() = default;
            IFACEMETHODIMP_(ULONG) AddRef() override { return 2; }
            IFACEMETHODIMP_(ULONG) Release() override { return 1; }
            IFACEMETHODIMP QueryInterface(REFIID iid, void** out) override
            {
                if (!out) return E_POINTER;
                *out = nullptr;
                if (iid == __uuidof(IUnknown) || iid == __uuidof(IRawElementProviderSimple)) *out = static_cast<IRawElementProviderSimple*>(this);
                else if (iid == __uuidof(IRawElementProviderFragment)) *out = static_cast<IRawElementProviderFragment*>(this);
                else if (iid == __uuidof(IRawElementProviderFragmentRoot)) *out = static_cast<IRawElementProviderFragmentRoot*>(this);
                else return E_NOINTERFACE;
                return S_OK;
            }

            IFACEMETHODIMP get_ProviderOptions(ProviderOptions* out) override { *out = ProviderOptions_ServerSideProvider; return S_OK; }
            IFACEMETHODIMP get_HostRawElementProvider(IRawElementProviderSimple** out) override
            {
                *out = nullptr;
                HWND w = window;
                return w ? UiaHostProviderFromHwnd(w, out) : UIA_E_ELEMENTNOTAVAILABLE;
            }
            IFACEMETHODIMP GetPatternProvider(PATTERNID, IUnknown** out) override { *out = nullptr; return S_OK; }
            IFACEMETHODIMP GetPropertyValue(PROPERTYID property, VARIANT* v) override
            {
                VariantInit(v); // empty: Windows answers for the window (its title, its place)
                if (property == UIA_IsKeyboardFocusablePropertyId) set_bool(v, true);
                if (property == UIA_HasKeyboardFocusPropertyId) set_bool(v, element_get_focus() == 0 && GetForegroundWindow() == window);
                return S_OK;
            }

            IFACEMETHODIMP Navigate(NavigateDirection direction, IRawElementProviderFragment** out) override
            {
                *out = nullptr;
                if (direction != NavigateDirection_FirstChild && direction != NavigateDirection_LastChild) return S_OK;
                std::vector<int> ids = element_ids();
                if (!ids.empty()) *out = item(direction == NavigateDirection_FirstChild ? ids.front() : ids.back());
                return S_OK;
            }
            IFACEMETHODIMP GetRuntimeId(SAFEARRAY** out) override { *out = nullptr; return S_OK; }
            IFACEMETHODIMP get_BoundingRectangle(UiaRect* out) override { *out = {}; return S_OK; }
            IFACEMETHODIMP GetEmbeddedFragmentRoots(SAFEARRAY** out) override { *out = nullptr; return S_OK; }
            IFACEMETHODIMP SetFocus() override { return S_OK; }
            IFACEMETHODIMP get_FragmentRoot(IRawElementProviderFragmentRoot** out) override { *out = this; return S_OK; }

            IFACEMETHODIMP ElementProviderFromPoint(double x, double y, IRawElementProviderFragment** out) override
            {
                *out = nullptr;
                HWND w = window;
                RECT r = {};
                POINT zero = {};
                if (!w || !GetClientRect(w, &r) || !ClientToScreen(w, &zero)) return S_OK;
                int id = element_at(x - zero.x, y - zero.y, r.right, r.bottom);
                if (id) *out = item(id);
                return S_OK;
            }
            IFACEMETHODIMP GetFocus(IRawElementProviderFragment** out) override
            {
                int id = element_get_focus();
                *out = id ? item(id) : nullptr;
                return S_OK;
            }
        };

        Root the_root;
        IRawElementProviderFragmentRoot* root() { return &the_root; }
        IRawElementProviderSimple* root_simple() { return &the_root; }

        // Tells UI Automation what changed since the last time. On the window's thread, no lock held
        void flush()
        {
            std::vector<std::pair<int, int>> changes;
            bool structure, focus;
            {
                std::lock_guard<std::mutex> g(told_lock);
                flush_posted = false;
                structure = structure_dirty;
                focus = focus_dirty;
                structure_dirty = focus_dirty = false;
                changes.swap(property_changes);
            }
            if (!UiaClientsAreListening()) return;
            if (structure) UiaRaiseStructureChangedEvent(root_simple(), StructureChangeType_ChildrenInvalidated, nullptr, 0);
            for (auto& c : changes)
            {
                Element e;
                if (!get_element(c.first, e)) continue;
                Item* it = new Item(c.first);
                VARIANT none, now;
                VariantInit(&none);
                VariantInit(&now);
                if (c.second == Label)
                {
                    set_text(&now, e.label);
                    UiaRaiseAutomationPropertyChangedEvent(it, UIA_NamePropertyId, none, now);
                }
                else if (c.second == Value)
                {
                    set_text(&now, e.value_text());
                    UiaRaiseAutomationPropertyChangedEvent(it, UIA_ValueValuePropertyId, none, now);
                    if (e.ranged)
                    {
                        VariantClear(&now);
                        now.vt = VT_R8;
                        now.dblVal = e.now;
                        UiaRaiseAutomationPropertyChangedEvent(it, UIA_RangeValueValuePropertyId, none, now);
                    }
                }
                else if (c.second == StateChange)
                {
                    set_bool(&now, e.enabled);
                    UiaRaiseAutomationPropertyChangedEvent(it, UIA_IsEnabledPropertyId, none, now);
                    if (e.role == CheckBox)
                    {
                        set_int(&now, e.checked ? ToggleState_On : ToggleState_Off);
                        UiaRaiseAutomationPropertyChangedEvent(it, UIA_ToggleToggleStatePropertyId, none, now);
                    }
                    else if ((e.role == RadioButton && e.checked) || e.selected) UiaRaiseAutomationEvent(it, UIA_SelectionItem_ElementSelectedEventId);
                }
                VariantClear(&now);
                it->Release();
            }
            if (focus)
            {
                int id = element_get_focus();
                if (id && GetForegroundWindow() == window)
                {
                    Item* it = new Item(id);
                    UiaRaiseAutomationEvent(it, UIA_AutomationFocusChangedEventId);
                    it->Release();
                }
            }
        }

        LRESULT CALLBACK window_proc(HWND w, UINT message, WPARAM wp, LPARAM lp)
        {
            WNDPROC next = old_proc;
            if (message == WM_GETOBJECT && static_cast<long>(lp) == static_cast<long>(UiaRootObjectId)) return UiaReturnRawElementProvider(w, wp, lp, root_simple());
            if (message == flush_message && flush_message != 0)
            {
                flush();
                return 0;
            }
            if (message == WM_ACTIVATE && LOWORD(wp) != WA_INACTIVE && element_get_focus() != 0) platform::element_focused(element_get_focus());
            if (message == WM_NCDESTROY)
            {
                UiaReturnRawElementProvider(w, 0, 0, nullptr);
                SetWindowLongPtrW(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(next));
                window = nullptr;
            }
            return CallWindowProcW(next, w, message, wp, lp);
        }

        // ---------------------------------------------------------------------------------------------------------------------------------
        // Which screen reader
        // ---------------------------------------------------------------------------------------------------------------------------------

        DWORD read_number(HKEY root_key, const wchar_t* key, const wchar_t* value, DWORD otherwise)
        {
            DWORD n = 0, size = sizeof n;
            return RegGetValueW(root_key, key, value, RRF_RT_REG_DWORD, nullptr, &n, &size) == ERROR_SUCCESS ? n : otherwise;
        }

        bool nvda_runs() { return FindWindowW(L"wxWindowClassNR", L"NVDA") != nullptr; }
        bool narrator_runs()
        {
            HANDLE m = OpenMutexW(SYNCHRONIZE, FALSE, L"NarratorRunning");
            if (m) CloseHandle(m);
            return m != nullptr || GetLastError() == ERROR_ACCESS_DENIED;
        }

        // NVDA's own way in (LGPL 2.1), used only when the game's folder has the file: it also works while the game is not the active window.
        // This extension does not include it; see the guide
        struct NvdaClient
        {
            using Test = unsigned long(__stdcall*)();
            using Say = unsigned long(__stdcall*)(const wchar_t*);
            Test test = nullptr, cancel = nullptr;
            Say speak = nullptr, braille = nullptr;
            NvdaClient()
            {
                wchar_t path[MAX_PATH + 32];
                DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
                while (n > 0 && path[n - 1] != L'\\') n--;
                HMODULE m = nullptr;
                for (const wchar_t* file : { L"nvdaControllerClient.dll", L"nvdaControllerClient64.dll" })
                {
                    if (m || n == 0) break;
                    wcscpy_s(path + n, MAX_PATH + 32 - n, file);
                    if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) m = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
                }
                if (!m) return;
                test = reinterpret_cast<Test>(reinterpret_cast<void*>(GetProcAddress(m, "nvdaController_testIfRunning")));
                cancel = reinterpret_cast<Test>(reinterpret_cast<void*>(GetProcAddress(m, "nvdaController_cancelSpeech")));
                speak = reinterpret_cast<Say>(reinterpret_cast<void*>(GetProcAddress(m, "nvdaController_speakText")));
                braille = reinterpret_cast<Say>(reinterpret_cast<void*>(GetProcAddress(m, "nvdaController_brailleMessage")));
            }
            bool works() const { return test && cancel && speak && braille && test() == 0; }
        };
        NvdaClient& nvda_client() { static NvdaClient c; return c; }

        using RaiseNotification = HRESULT(WINAPI*)(IRawElementProviderSimple*, NotificationKind, NotificationProcessing, BSTR, BSTR);

        bool notify(const std::string& text, bool assertive)
        {
            // Windows 10 1709 and newer
            static RaiseNotification raise = []
            {
                HMODULE m = GetModuleHandleW(L"UIAutomationCore.dll");
                return m ? reinterpret_cast<RaiseNotification>(reinterpret_cast<void*>(GetProcAddress(m, "UiaRaiseNotificationEvent"))) : nullptr;
            }();
            if (!raise || !hook_window()) return false;
            BSTR t = SysAllocString(wide(text).c_str()), id = SysAllocString(L"GMAccessibility");
            HRESULT r = raise(root_simple(), NotificationKind_Other, assertive ? NotificationProcessing_ImportantMostRecent : NotificationProcessing_All, t, id);
            SysFreeString(t);
            SysFreeString(id);
            return SUCCEEDED(r);
        }

        // ---------------------------------------------------------------------------------------------------------------------------------
        // Speech: SAPI, on a thread of its own
        // ---------------------------------------------------------------------------------------------------------------------------------

        // Windows' newer voices are not in SAPI's own list, but SAPI speaks them
        const wchar_t* const kVoiceLists[] = { SPCAT_VOICES, L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech_OneCore\\Voices" };

        class Speech
        {
        public:
            ~Speech() { stop(); }

            void post(std::function<void()> job)
            {
                std::lock_guard<std::mutex> g(lock_);
                if (!thread_.joinable())
                {
                    quit_ = false;
                    if (!wake_) wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
                    thread_ = std::thread([this] { run(); });
                }
                jobs_.push_back(std::move(job));
                SetEvent(wake_);
            }

            void stop()
            {
                {
                    std::lock_guard<std::mutex> g(lock_);
                    if (!thread_.joinable()) return;
                    quit_ = true;
                    SetEvent(wake_);
                }
                thread_.join();
                thread_ = std::thread();
            }

            void speak(const Utterance& u)
            {
                if (!make_voice()) { speech_event(u.id, SpeechFailed); return; }
                Com<ISpObjectToken> token;
                if (!u.voice.empty())
                {
                    if (SUCCEEDED(CoCreateInstance(CLSID_SpObjectToken, nullptr, CLSCTX_ALL, __uuidof(ISpObjectToken), reinterpret_cast<void**>(token.out())))
                        && FAILED(token->SetId(nullptr, wide(u.voice).c_str(), FALSE))) token.reset();
                }
                if (FAILED(voice_->SetVoice(token.p)) && token) voice_->SetVoice(nullptr);
                // SAPI: -10 is a third of the speed, 10 three times
                voice_->SetRate(std::clamp(long(std::lround(10 * std::log(u.rate) / std::log(3.0))), -10L, 10L));
                voice_->SetVolume(USHORT(std::lround(u.volume * 100)));
                paused_ = false;
                voice_->Resume();

                // The pitch only goes in as XML. places_ says which letter of the text each letter that SAPI counts is:
                // it counts the letters of the tag, and "&lt;" as one
                std::u16string t = to_utf16(u.text);
                std::wstring xml;
                places_.clear();
                text_ = u.text;
                int pitch = std::clamp(int(std::lround(10 * std::log(u.pitch) / std::log(4.0 / 3.0))), -10, 10);
                bool as_xml = pitch != 0;
                if (as_xml)
                {
                    xml = L"<pitch absmiddle=\"" + std::to_wstring(pitch) + L"\"/>";
                    places_.assign(xml.size(), 0);
                }
                for (std::size_t i = 0; i < t.size(); i++)
                {
                    std::wstring c(1, wchar_t(t[i]));
                    if (as_xml && t[i] == u'<') c = L"&lt;";
                    if (as_xml && t[i] == u'>') c = L"&gt;";
                    if (as_xml && t[i] == u'&') c = L"&amp;";
                    xml += c;
                    places_.push_back(i);
                }
                places_.push_back(t.size());
                ULONG stream = 0;
                HRESULT r = voice_->Speak(xml.c_str(), DWORD(SPF_ASYNC) | DWORD(as_xml ? SPF_IS_XML : SPF_IS_NOT_XML), &stream);
                if (FAILED(r)) { speech_event(u.id, SpeechFailed); return; }
                stream_ = stream;
                utterance_ = u.id;
            }

            void silence()
            {
                utterance_ = 0;
                if (!voice_) return;
                voice_->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
                if (paused_) voice_->Resume();
                paused_ = false;
            }

            void pause(bool on)
            {
                if (!voice_ || paused_ == on) return;
                if (on) voice_->Pause(); else voice_->Resume();
                paused_ = on;
            }

            static void list(const VoicesCallback& callback)
            {
                std::vector<Voice> found;
                std::string standard;
                for (const wchar_t* place : kVoiceLists)
                {
                    Com<ISpObjectTokenCategory> category;
                    Com<IEnumSpObjectTokens> all;
                    if (FAILED(CoCreateInstance(CLSID_SpObjectTokenCategory, nullptr, CLSCTX_ALL, __uuidof(ISpObjectTokenCategory), reinterpret_cast<void**>(category.out())))
                        || FAILED(category->SetId(place, FALSE)) || FAILED(category->EnumTokens(nullptr, nullptr, all.out())) || !all) continue;
                    LPWSTR id = nullptr;
                    if (place == kVoiceLists[0] && SUCCEEDED(category->GetDefaultTokenId(&id))) { standard = narrow(id); CoTaskMemFree(id); }
                    for (;;)
                    {
                        Com<ISpObjectToken> token;
                        if (all->Next(1, token.out(), nullptr) != S_OK) break;
                        Voice v;
                        LPWSTR s = nullptr;
                        if (FAILED(token->GetId(&s))) continue;
                        v.id = narrow(s);
                        CoTaskMemFree(s);
                        if (SUCCEEDED(token->GetStringValue(nullptr, &s))) { v.name = narrow(s); CoTaskMemFree(s); }
                        Com<ISpDataKey> attributes;
                        if (SUCCEEDED(token->OpenKey(L"Attributes", attributes.out())) && SUCCEEDED(attributes->GetStringValue(L"Language", &s)))
                        {
                            wchar_t name[LOCALE_NAME_MAX_LENGTH] = L"";
                            if (LCIDToLocaleName(std::wcstoul(s, nullptr, 16), name, LOCALE_NAME_MAX_LENGTH, 0)) v.language = narrow(name);
                            CoTaskMemFree(s);
                        }
                        found.push_back(std::move(v));
                    }
                }
                for (auto& v : found) v.is_default = v.id == standard;
                callback(!found.empty(), found);
            }

        private:
            bool make_voice()
            {
                if (voice_) return true;
                if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, __uuidof(ISpVoice), reinterpret_cast<void**>(voice_.out())))) return false;
                ULONGLONG wanted = SPFEI(SPEI_START_INPUT_STREAM) | SPFEI(SPEI_END_INPUT_STREAM) | SPFEI(SPEI_WORD_BOUNDARY);
                voice_->SetInterest(wanted, wanted);
                voice_->SetNotifyWin32Event();
                heard_ = voice_->GetNotifyEventHandle();
                return true;
            }

            void events()
            {
                SPEVENT e = {};
                while (voice_ && voice_->GetEvents(1, &e, nullptr) == S_OK)
                {
                    int id = e.ulStreamNum == stream_ ? utterance_ : 0;
                    if (id == 0) continue;
                    if (e.eEventId == SPEI_START_INPUT_STREAM) speech_event(id, Started);
                    else if (e.eEventId == SPEI_WORD_BOUNDARY)
                    {
                        std::size_t last = places_.size() - 1, from = std::min<std::size_t>(std::size_t(e.lParam), last), to = std::min<std::size_t>(from + std::size_t(e.wParam), last);
                        std::size_t a = utf16_to_byte(text_, places_[from]), b = utf16_to_byte(text_, places_[to]);
                        speech_event(id, Word, int(a), int(b > a ? b - a : 0));
                    }
                    else if (e.eEventId == SPEI_END_INPUT_STREAM)
                    {
                        utterance_ = 0;
                        speech_event(id, Finished); // may post the next text
                    }
                }
            }

            void run()
            {
                CoInitializeEx(nullptr, COINIT_MULTITHREADED);
                for (;;)
                {
                    HANDLE waits[2] = { wake_, heard_ };
                    WaitForMultipleObjects(heard_ ? 2 : 1, waits, FALSE, INFINITE);
                    for (;;)
                    {
                        std::function<void()> job;
                        {
                            std::lock_guard<std::mutex> g(lock_);
                            if (jobs_.empty()) break;
                            job = std::move(jobs_.front());
                            jobs_.erase(jobs_.begin());
                        }
                        job();
                    }
                    events();
                    std::lock_guard<std::mutex> g(lock_);
                    if (quit_ && jobs_.empty()) break;
                }
                if (voice_) voice_->Speak(nullptr, SPF_ASYNC | SPF_PURGEBEFORESPEAK, nullptr);
                heard_ = nullptr;
                utterance_ = 0;
                voice_.reset();
                CoUninitialize();
            }

            std::mutex lock_;
            std::thread thread_;
            HANDLE wake_ = nullptr;
            std::vector<std::function<void()>> jobs_;
            bool quit_ = false;
            // only on the thread
            Com<ISpVoice> voice_;
            HANDLE heard_ = nullptr;
            ULONG stream_ = 0;
            int utterance_ = 0;
            bool paused_ = false;
            std::string text_;
            std::vector<std::size_t> places_;
        };
        // Never destroyed: a DLL's last moments are no place to wait for a thread. accessibility_shutdown stops it
        Speech& speech() { static Speech* s = new Speech; return *s; }

        // ---------------------------------------------------------------------------------------------------------------------------------
        // Looking at the settings once a second while the game listens
        // ---------------------------------------------------------------------------------------------------------------------------------

        std::thread watcher;
        std::mutex watch_lock;
        std::condition_variable watch_wake;
        bool watching = false;
    }

    namespace platform
    {
        const char* name() { return "Windows"; }

        void start() { hook_window(); }

        void stop()
        {
            speech().stop();
            HWND w = window;
            if (w && GetWindowThreadProcessId(w, nullptr) == GetCurrentThreadId() && reinterpret_cast<WNDPROC>(GetWindowLongPtrW(w, GWLP_WNDPROC)) == &window_proc)
            {
                UiaReturnRawElementProvider(w, 0, 0, nullptr);
                SetWindowLongPtrW(w, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_proc));
                window = nullptr;
            }
        }

        int reader(std::string& name)
        {
            if (nvda_runs()) name = "NVDA";
            else if (FindWindowW(L"JFWUI2", nullptr)) name = "JAWS";
            else if (narrator_runs()) name = "Narrator";
            if (!name.empty()) return On;
            BOOL on = FALSE; // what other screen readers set
            return SystemParametersInfoW(SPI_GETSCREENREADER, 0, &on, 0) && on ? On : Off;
        }

        int announce(const std::string& text, bool assertive)
        {
            std::string who;
            bool on = reader(who) == On;
            if (who == "NVDA" && nvda_client().works())
            {
                std::wstring t = wide(text);
                if (assertive) nvda_client().cancel();
                nvda_client().braille(t.c_str());
                return nvda_client().speak(t.c_str()) == 0 ? Ok : Failed;
            }
            bool sent = notify(text, assertive); // also without a known screen reader: another program may listen
            return !on ? NoScreenReader : sent ? Ok : Failed;
        }

        int announce_stop()
        {
            std::string who;
            if (reader(who) != On) return NoScreenReader;
            if (who == "NVDA" && nvda_client().works()) return nvda_client().cancel() == 0 ? Ok : Failed;
            return notify(" ", true) ? Ok : Failed; // something new and empty takes the place of what is being said
        }

        Settings settings()
        {
            Settings s;
            BOOL on = FALSE;
            if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &on, 0)) s.reduce_motion = on ? Off : On;
            HIGHCONTRASTW hc = { sizeof hc, 0, nullptr };
            if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0)) s.high_contrast = hc.dwFlags & HCF_HIGHCONTRASTON ? On : Off;
            if (SystemParametersInfoW(SPI_GETSHOWSOUNDS, 0, &on, 0)) s.captions = on ? On : Off;
            const wchar_t* themes = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
            s.reduce_transparency = read_number(HKEY_CURRENT_USER, themes, L"EnableTransparency", 1) ? Off : On;
            s.dark_mode = read_number(HKEY_CURRENT_USER, themes, L"AppsUseLightTheme", 1) ? Off : On;
            bool filter = read_number(HKEY_CURRENT_USER, L"Software\\Microsoft\\ColorFiltering", L"Active", 0) != 0;
            DWORD kind = read_number(HKEY_CURRENT_USER, L"Software\\Microsoft\\ColorFiltering", L"FilterType", 0);
            s.invert_colors = filter && (kind == 1 || kind == 2) ? On : Off; // 0 grey, 1 inverted, 2 grey inverted, 3-5 colour blindness
            s.color_help = filter && kind != 1 ? On : Off;
            s.mono_audio = read_number(HKEY_CURRENT_USER, L"Software\\Microsoft\\Multimedia\\Audio", L"AccessibilityMonoMixState", 0) ? On : Off;
            s.text_scale = read_number(HKEY_CURRENT_USER, L"Software\\Microsoft\\Accessibility", L"TextScaleFactor", 100) / 100.0;
            return s;
        }

        void watch(bool on)
        {
            std::unique_lock<std::mutex> g(watch_lock);
            if (watching == on) return;
            watching = on;
            if (on)
            {
                watcher = std::thread([]
                {
                    std::unique_lock<std::mutex> h(watch_lock);
                    while (watching)
                    {
                        watch_wake.wait_for(h, std::chrono::seconds(1));
                        if (!watching) break;
                        h.unlock();
                        settings_changed();
                        h.lock();
                    }
                });
                return;
            }
            watch_wake.notify_all();
            std::thread t = std::move(watcher);
            g.unlock();
            t.join();
        }

        void voices(VoicesCallback callback) { speech().post([callback] { Speech::list(callback); }); }

        bool speak(const Utterance& u) { speech().post([u] { speech().speak(u); }); return true; }
        void speak_stop() { speech().post([] { speech().silence(); }); }
        int speak_pause() { speech().post([] { speech().pause(true); }); return Ok; }
        int speak_resume() { speech().post([] { speech().pause(false); }); return Ok; }

        void element_changed(int id, Change what)
        {
            if (what == Place) return; // screen readers ask for the place when they need it
            hook_window();
            std::lock_guard<std::mutex> g(told_lock);
            if (what == Structure) structure_dirty = true;
            else
            {
                std::pair<int, int> c(id, what);
                if (std::find(property_changes.begin(), property_changes.end(), c) == property_changes.end()) property_changes.push_back(c);
            }
            if (!flush_posted && window) { flush_posted = true; ask_flush(); }
        }

        void element_focused(int)
        {
            std::lock_guard<std::mutex> g(told_lock);
            focus_dirty = true;
            if (!flush_posted && window) { flush_posted = true; ask_flush(); }
        }
    }
}
#endif
