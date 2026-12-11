#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace oddly
{
// JUCE 8 creates Windows peers with the Direct2D renderer. Wine's Direct2D / DXGI support is
// incomplete: the host frame appears, nothing is painted inside it, then the host crashes.
// Under Wine, switch the peer to JUCE's software renderer (engine 0). Real Windows keeps D2D.
// Call from the editor's parentHierarchyChanged() (the peer exists once the host attaches it).
inline bool runningUnderWine()
{
   #if JUCE_WINDOWS
    static const bool wine = []
    {
        if (auto* ntdll = ::GetModuleHandleW (L"ntdll.dll"))
            return ::GetProcAddress (ntdll, "wine_get_version") != nullptr;
        return false;
    }();
    return wine;
   #else
    return false;
   #endif
}

inline void useSafeRenderer (juce::Component& c)
{
    if (! runningUnderWine())
        return;

    if (auto* peer = c.getPeer())
        if (peer->getCurrentRenderingEngine() != 0)
            peer->setCurrentRenderingEngine (0);
}
// JUCE 8 only flushes deferred repaints from a DXGI VBlank thread. Under Wine that thread often
// never attaches to the window's monitor, so nothing is ever repainted. Call this from a UI timer.
inline void pumpRepaints (juce::Component& c)
{
    if (! runningUnderWine())
        return;

    if (auto* peer = c.getPeer())
        peer->performAnyPendingRepaintsNow();
}
} // namespace oddly
