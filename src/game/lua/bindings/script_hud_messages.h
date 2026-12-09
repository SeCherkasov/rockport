#pragma once

namespace nfs::lua {

// Script-side HUD events and localized/debug text delivery through the
// current player's activity interface.
class ScriptHudMessages final {
public:
    static void ShowGPS(char flag);
    static void ShowTimeExtension(unsigned seconds);
    static void ShowScreenMessage();
    static void ShowLocalizedMessage(const char* name);
    static void ShowTimeExtensionIncoming(const volatile unsigned* seconds);
};

} // namespace nfs::lua
