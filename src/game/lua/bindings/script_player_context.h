#pragma once

namespace nfs::lua {
// Script access to a selected player and the shared navigation destination.
class ScriptPlayerContext final {
public:
    static void* Element(int which);
    // Tests the selected simulation element against the live local-player list.
    static bool IsLocalElement(void* element);
    static void Navigate(void* instance, void* marker, unsigned range,
                         unsigned char engage);
    static void NavigateIncoming(volatile unsigned* arguments);
};
} // namespace nfs::lua
