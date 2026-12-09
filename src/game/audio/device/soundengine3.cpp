#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::sweep50 {
}  // namespace nfs::sweep50



// More of the sound engine library around 0x00864960 (CreateEngine, in
// msvc/writewidestring.cpp) and the device object it builds; belongs next to
// audio/soundengine.cpp and audio/soundengine2.cpp. The EA split has the
// whole range in unassigned_29.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x00866E00, 22 bytes. Narrows `count` 32-bit samples to their low 16
// bits, source in edx (stride 4), target in esi (stride 2); a count of
// zero or less writes nothing. The answer left in eax is the final index
// (0 when nothing was written). Signed count (`jle`, `jl`).
int NarrowBody_866e00(int count, unsigned short* target,
                      const unsigned* source) {
    int index = 0;
    if (count > 0) {
        do {
            // Only the low half of each source word is read, as the
            // original's 16-bit load at 0x00866E07.
            target[index] =
                reinterpret_cast<const unsigned short*>(source)[index * 2];
            ++index;
        } while (index < count);
    }
    return index;
}

}  // namespace

// 0x00864EF0, 26 bytes. Hangs the engine's three hooks: +0x4, +0x8 and
// +0xC take the three words after the engine (CreateEngine passes the
// receive and send callbacks 0x008661C0 and 0x008661F0 and the device).
// eax still holds the engine at the `ret`. Cdecl, bare `ret`.
void* SetHooks_864ef0(void* engine, void* first, void* second, void* third) {
    At<void*>(engine, 0x8) = second;
    At<void*>(engine, 0x4) = first;
    At<void*>(engine, 0xc) = third;
    return engine;
}

}  // namespace nfs::audio

namespace nfs::audio {

// The count in ecx (0x00866E02), the source in edx and the target in esi
// (0x00866E07, 0x00866E0B), none written first; no stack words. No call
// site or pointer is left in the image.
NFS_TAKE_ECX_ESI_EDX_CDECL_R(0, int, Narrow_866e00,
                             ([[maybe_unused]] int count,
                              [[maybe_unused]] unsigned short* target,
                              [[maybe_unused]] const unsigned* source),
                             NarrowBody_866e00)

}  // namespace nfs::audio

NFS_BIND_CODE(0x00864ef0, nfs::audio::SetHooks_864ef0);
NFS_DIAGNOSTIC_CODE(0x00864ef0, nfs::audio::SetHooks_864ef0);
NFS_BIND_CODE(0x00866e00, nfs::audio::Narrow_866e00);
NFS_DIAGNOSTIC_CODE(0x00866e00, nfs::audio::Narrow_866e00);
