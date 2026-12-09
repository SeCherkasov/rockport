#pragma once

namespace nfs::frontend {
// Current-car HUD parts supply both the package path and column palette.
class HudCustomization {
public:
    static void* ResolvePart(unsigned column);
    static unsigned ReadColour(int mode, unsigned column);
    static bool WritePath(int mode, char* destination);

    // Native cdecl entries borrow the caller's actual argument cells.
    static void* ResolvePartArguments(volatile unsigned* incoming);
    static unsigned ReadColourArguments(volatile unsigned* incoming);
    static unsigned WritePathArguments(volatile unsigned* incoming);
};
}
