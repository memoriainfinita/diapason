// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Announcements to screen readers on Windows, as UI Automation notifications.
//
// JUCE's AccessibilityHandler::postAnnouncement speaks through SAPI on Windows whenever any UI
// Automation client listens (a password manager or an automation tool is enough) or a screen
// reader runs: the tuner then talks out loud to people who did not ask for it, and next to
// NVDA or JAWS it speaks in a second voice. A notification event is read by the screen reader in
// its own voice, follows its user's settings, and says nothing when there is no screen reader.
//
// Only public Win32 here, no JUCE: the editor passes its window handle and the text.
// UiaRaiseNotificationEvent exists from Windows 10 1709 on; it is looked up at run time, and
// without it there is no announcement (never SAPI).
//
// NVDA says a notification only while its focus is in the same application as the element that
// raises it (NVDAObjects/UIA/__init__.py, event_UIA_notification, which compares app modules: "Do
// not announce notifications from background apps"). With the host in front, NVDA 2026.3.1 says
// every one; the misses seen before were runs where the focus had left the host.
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
 #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <oleauto.h>
#include <uiautomation.h>

#include "AnnounceWindows.h"

#pragma comment(lib, "oleaut32.lib")

namespace
{
using HostProviderFromHwnd = HRESULT (WINAPI*) (HWND, IRawElementProviderSimple**);
using RaiseNotification = HRESULT (WINAPI*) (IRawElementProviderSimple*, NotificationKind, NotificationProcessing,
                                              BSTR, BSTR);
using ClientsAreListening = BOOL (WINAPI*) ();

struct Uia
{
    HostProviderFromHwnd hostProvider = nullptr;
    RaiseNotification raise = nullptr;
    ClientsAreListening listening = nullptr;

    Uia()
    {
        // already loaded by JUCE's own accessibility; this only takes a reference
        if (auto* dll = LoadLibraryW (L"UIAutomationCore.dll"))
        {
            hostProvider = reinterpret_cast<HostProviderFromHwnd> (GetProcAddress (dll, "UiaHostProviderFromHwnd"));
            raise = reinterpret_cast<RaiseNotification> (GetProcAddress (dll, "UiaRaiseNotificationEvent"));
            listening = reinterpret_cast<ClientsAreListening> (GetProcAddress (dll, "UiaClientsAreListening"));
        }
    }
};

const Uia& uia()
{
    static const Uia instance;
    return instance;
}
} // namespace

bool diapasonAnnounceWindows (void* element, const wchar_t* text)
{
    const auto& api = uia();
    if (element == nullptr || api.raise == nullptr)
        return false;
    if (api.listening != nullptr && !api.listening())
        return false;

    // JUCE's element is a COM object whose first base is IRawElementProviderSimple
    IRawElementProviderSimple* provider = nullptr;
    if (FAILED (static_cast<IUnknown*> (element)->QueryInterface (IID_PPV_ARGS (&provider))) || provider == nullptr)
        return false;

    BSTR message = SysAllocString (text);
    // one activity for every reading: a newer one replaces any that is still waiting to be said
    BSTR activity = SysAllocString (L"diapason.tuning");
    const HRESULT hr = api.raise (provider, NotificationKind_Other, NotificationProcessing_MostRecent, message, activity);
    SysFreeString (activity);
    SysFreeString (message);
    provider->Release();
    return SUCCEEDED (hr);
}
