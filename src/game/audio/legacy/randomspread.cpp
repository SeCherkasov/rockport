#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
unsigned AdvanceCounter_81eb58();
}  // namespace nfs::audio



// A random spread for the voice start paths (voicegroupstart.cpp,
// bankentrystart.cpp): a width in 16.16 turned into a signed offset.

namespace nfs::audio {

// 0x0081EB58, AdvanceCounter_81eb58 (audio/devicetables.cpp): cdecl, no
// arguments; the next word of the six-word generator.
using Next826377Fn = unsigned();

// 0x00826377, 47 bytes. The width is clamped to 0..0x10000 (signed); the
// low fifteen bits of the next generator word (0x0081EB58), less 0x4000,
// are multiplied by it and shifted right by fourteen (arithmetic), so the
// answer lies in -width..width. Cdecl, bare `ret`.
int Spread_826377(int width) {
    if (width > 0x10000) {
        width = 0x10000;
    } else if (width < 0) {
        width = 0;
    }
    const int sample = static_cast<int>(
                           ::nfs::Named<Next826377Fn>(&::nfs::audio::AdvanceCounter_81eb58)() &
                           0x7fffu) -
                       0x4000;
    return (sample * width) >> 14;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00826377, nfs::audio::Spread_826377);
NFS_DIAGNOSTIC_CODE(0x00826377, nfs::audio::Spread_826377);
