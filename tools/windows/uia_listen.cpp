// A small stand-in for a screen reader: finds the demo's window, prints its elements as UI Automation shows them, presses and changes some of
// them, and prints every announcement, focus change and property change that arrives.
//     cl /std:c++17 /EHsc uia_listen.cpp        uia_listen.exe [seconds] [press]
#include <windows.h>
#include <ole2.h>
#include <uiautomation.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#pragma comment(lib, "ole32")
#pragma comment(lib, "oleaut32")
#pragma comment(lib, "user32")

static ULONGLONG begun = GetTickCount64();
static void say(const std::wstring& t)
{
    char b[4096];
    int n = WideCharToMultiByte(CP_UTF8, 0, t.c_str(), -1, b, sizeof b, nullptr, nullptr);
    printf("%6llu %s\n", GetTickCount64() - begun, n ? b : "(long)");
    fflush(stdout);
}
template<class T> static std::wstring text(T* e, HRESULT (STDMETHODCALLTYPE T::*get)(BSTR*))
{
    BSTR b = nullptr;
    std::wstring s;
    if (SUCCEEDED((e->*get)(&b)) && b) s = b;
    SysFreeString(b);
    return s;
}
static std::wstring describe(IUIAutomationElement* e)
{
    std::wstring s = text(e, &IUIAutomationElement::get_CurrentLocalizedControlType) + L" '" + text(e, &IUIAutomationElement::get_CurrentName) + L"'";
    std::wstring help = text(e, &IUIAutomationElement::get_CurrentHelpText);
    if (!help.empty()) s += L" help '" + help + L"'";
    BOOL on = TRUE;
    e->get_CurrentIsEnabled(&on);
    if (!on) s += L" disabled";
    e->get_CurrentHasKeyboardFocus(&on);
    if (on) s += L" focused";
    IUIAutomationTogglePattern* t = nullptr;
    if (SUCCEEDED(e->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(&t))) && t) { ToggleState v; t->get_CurrentToggleState(&v); s += v ? L" checked" : L" not checked"; t->Release(); }
    IUIAutomationSelectionItemPattern* i = nullptr;
    if (SUCCEEDED(e->GetCurrentPatternAs(UIA_SelectionItemPatternId, IID_PPV_ARGS(&i))) && i) { i->get_CurrentIsSelected(&on); s += on ? L" selected" : L" not selected"; i->Release(); }
    IUIAutomationRangeValuePattern* r = nullptr;
    if (SUCCEEDED(e->GetCurrentPatternAs(UIA_RangeValuePatternId, IID_PPV_ARGS(&r))) && r) { double v; r->get_CurrentValue(&v); s += L" range " + std::to_wstring(int(v)); r->Release(); }
    IUIAutomationValuePattern* v = nullptr;
    if (SUCCEEDED(e->GetCurrentPatternAs(UIA_ValuePatternId, IID_PPV_ARGS(&v))) && v) { s += L" value '" + text(v, &IUIAutomationValuePattern::get_CurrentValue) + L"'"; v->Release(); }
    RECT p = {};
    e->get_CurrentBoundingRectangle(&p);
    s += L" at " + std::to_wstring(p.left) + L"," + std::to_wstring(p.top) + L" " + std::to_wstring(p.right - p.left) + L"x" + std::to_wstring(p.bottom - p.top);
    return s;
}

struct Handler : IUIAutomationNotificationEventHandler, IUIAutomationFocusChangedEventHandler, IUIAutomationPropertyChangedEventHandler, IUIAutomationStructureChangedEventHandler
{
    DWORD process = 0;
    std::atomic<ULONG> count{ 1 };
    STDMETHODIMP_(ULONG) AddRef() override { return ++count; }
    STDMETHODIMP_(ULONG) Release() override { return --count; } // lives as long as the program
    STDMETHODIMP QueryInterface(REFIID id, void** out) override
    {
        *out = nullptr;
        if (id == __uuidof(IUnknown) || id == __uuidof(IUIAutomationNotificationEventHandler)) *out = static_cast<IUIAutomationNotificationEventHandler*>(this);
        else if (id == __uuidof(IUIAutomationFocusChangedEventHandler)) *out = static_cast<IUIAutomationFocusChangedEventHandler*>(this);
        else if (id == __uuidof(IUIAutomationPropertyChangedEventHandler)) *out = static_cast<IUIAutomationPropertyChangedEventHandler*>(this);
        else if (id == __uuidof(IUIAutomationStructureChangedEventHandler)) *out = static_cast<IUIAutomationStructureChangedEventHandler*>(this);
        else return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    STDMETHODIMP HandleNotificationEvent(IUIAutomationElement*, NotificationKind, NotificationProcessing how, BSTR t, BSTR id) override
    {
        say(L"ANNOUNCED '" + std::wstring(t ? t : L"") + L"' processing " + std::to_wstring(how) + L" from " + (id ? id : L""));
        return S_OK;
    }
    STDMETHODIMP HandleFocusChangedEvent(IUIAutomationElement* e) override
    {
        int p = 0;
        if (SUCCEEDED(e->get_CurrentProcessId(&p)) && DWORD(p) == process) say(L"FOCUS " + describe(e));
        return S_OK;
    }
    STDMETHODIMP HandlePropertyChangedEvent(IUIAutomationElement* e, PROPERTYID id, VARIANT v) override
    {
        std::wstring now = v.vt == VT_BSTR ? v.bstrVal : v.vt == VT_R8 ? std::to_wstring(int(v.dblVal)) : v.vt == VT_I4 ? std::to_wstring(v.lVal) : v.vt == VT_BOOL ? (v.boolVal ? L"true" : L"false") : L"?";
        say(L"CHANGED " + text(e, &IUIAutomationElement::get_CurrentName) + L" property " + std::to_wstring(id) + L" = " + now);
        return S_OK;
    }
    STDMETHODIMP HandleStructureChangedEvent(IUIAutomationElement*, StructureChangeType, SAFEARRAY*) override { say(L"STRUCTURE"); return S_OK; }
};

int main(int n, char** a)
{
    int seconds = n > 1 ? atoi(a[1]) : 40;
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    IUIAutomation5* ui = nullptr;
    if (FAILED(CoCreateInstance(CLSID_CUIAutomation8, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&ui)))) return 1;
    HWND w = nullptr;
    for (int i = 0; i < 200 && !w; i++, Sleep(100)) w = FindWindowW(L"YYGameMakerYY", nullptr);
    if (!w) { puts("no game window"); return 2; }
    Sleep(500);
    IUIAutomationElement* window = nullptr;
    ui->ElementFromHandle(w, &window);
    if (!window) { puts("no element for the window"); return 3; }
    static Handler h;
    GetWindowThreadProcessId(w, &h.process);
    PROPERTYID watch[] = { UIA_NamePropertyId, UIA_ValueValuePropertyId, UIA_RangeValueValuePropertyId, UIA_ToggleToggleStatePropertyId, UIA_IsEnabledPropertyId };
    HRESULT r1 = ui->AddNotificationEventHandler(window, TreeScope_Subtree, nullptr, &h);
    HRESULT r2 = ui->AddFocusChangedEventHandler(nullptr, &h);
    HRESULT r3 = ui->AddPropertyChangedEventHandlerNativeArray(window, TreeScope_Subtree, nullptr, &h, watch, 5);
    HRESULT r4 = ui->AddStructureChangedEventHandler(window, TreeScope_Subtree, nullptr, &h);
    printf("listening %lx %lx %lx %lx\n", r1, r2, r3, r4);
    say(L"WINDOW " + describe(window));

    IUIAutomationCondition* all = nullptr;
    ui->get_ControlViewCondition(&all);
    IUIAutomationElementArray* list = nullptr;
    window->FindAll(TreeScope_Descendants, all, &list);
    int count = 0;
    if (list) list->get_Length(&count);
    for (int i = 0; i < count; i++)
    {
        IUIAutomationElement* e = nullptr;
        list->GetElement(i, &e);
        say(L"  " + describe(e));
        if (n > 2)
        {
            std::wstring name = text(e, &IUIAutomationElement::get_CurrentName);
            IUIAutomationInvokePattern* p = nullptr;
            IUIAutomationTogglePattern* t = nullptr;
            IUIAutomationRangeValuePattern* r = nullptr;
            HRESULT did = E_FAIL;
            if (name == L"Play" && SUCCEEDED(e->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(&p))) && p) did = p->Invoke();
            if (name == L"Music" && SUCCEEDED(e->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(&t))) && t) did = t->Toggle();
            if (name == L"Volume" && SUCCEEDED(e->GetCurrentPatternAs(UIA_RangeValuePatternId, IID_PPV_ARGS(&r))) && r) did = r->SetValue(100);
            if (name == L"Play online" && SUCCEEDED(e->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(&p))) && p) { did = p->Invoke(); say(L"  a disabled button answers " + std::to_wstring(did)); }
            else if (did != E_FAIL) say(L"  pressed: " + std::to_wstring(did));
            if (name == L"Hard") e->SetFocus();
        }
        // what lies at its middle must be the element itself
        RECT p = {};
        e->get_CurrentBoundingRectangle(&p);
        IUIAutomationElement* hit = nullptr;
        BOOL same = FALSE;
        if (p.right > p.left && WindowFromPoint({ (p.left + p.right) / 2, (p.top + p.bottom) / 2 }) == w && SUCCEEDED(ui->ElementFromPoint({ (p.left + p.right) / 2, (p.top + p.bottom) / 2 }, &hit)) && hit)
        {
            ui->CompareElements(e, hit, &same);
            if (!same) say(L"  WRONG: at its place is " + describe(hit));
        }
    }
    printf("%d elements\n", count);
    fflush(stdout);
    for (int i = 0; i < seconds * 10 && IsWindow(w); i++) Sleep(100);
    say(IsWindow(w) ? L"end" : L"the window closed");
    ExitProcess(0);
}
