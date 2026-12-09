#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void* NFS_THISCALL Lookup_739730(void* self, void* first, void* second);
}  // namespace nfs::car
namespace nfs::math {
int CompositeWheel32(void* first, void* second, void* third, unsigned colour);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::world {
}  // namespace nfs::world



// 0x00749A00, 415 bytes, cdecl, bare `ret`. One caller: 0x007535E0.
//
// The frame, resolved mechanically (E is esp at entry; `sub esp,0x10` gives
// the locals E-0x10..E-1, and the five words the body reads out of the
// incoming frame are E+4, E+8, E+0xC, E+0x10 and E+0x14):
//   E-0x10 -- RED.        E-0xC -- the first surface.
//   E-0x8  -- the third surface.  E-0x4 -- the mode flag.
// The two objects the body keeps in registers, the second surface in ebp and
// the third in edx, are read back out of the frame at 0x00749B13..0x00749B29
// so that the arm entered at 0x00749B32 with no palette finds them where the
// arm that built one leaves them; on the no-palette road the registers already
// hold the same values, which is why MSVC could share the tail.
//
// Three surfaces are resolved out of three names by 0x00503400, and a null
// first one is not a failure -- it answers one, where every other refusal
// answers zero. The mode flag is `[first+0x4A] == 0x20`, and the other two
// have to agree with it: with the flag up both must be 0x20, with it down
// neither may be.
//
// The palette is the record at +0x48 of the table, indexed by the fifth word.
// When there is one, four of its fields -- RED, GREEN, BLUE and GLOSS, each
// found by its own string hash and taken from +0x4 of what comes back -- are
// packed into one word, gloss highest and red lowest; when there is not, the
// word is 0xFFFFFFFF.
//
// Past the two halfword checks at +0x44 and +0x46, which all three surfaces
// must answer alike, the work goes to 0x0073B640 with the flag up and to
// 0x0073B470 with it down, and their answer is ours.

namespace nfs::frontend {
namespace {

// 0x00503400: cdecl, three stack words. Still the original's.
using ResolveFn = void*(void* name, int second, int third);
// 0x00460BF0: cdecl, one stack word. Ours: nfs::str::Hash.
using HashFn = unsigned(const char* text);
// 0x00739730: thiscall, two stack words, `ret 0x8`. Ours:
// nfs::car::Lookup_739730.
using LookupFn = void* NFS_THISCALL(void* self, void* key, void* second);
// 0x0073B640 and 0x0073B470: cdecl, four stack words. The second is ours:
// nfs::world::BlendIndexedLayers_73b470.
using BlendFn = int(void* first, void* second, void* third, unsigned style);

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x00749A89, 0x00749AB2, 0x00749ACF and 0x00749AF1: the same three steps.
__attribute__((always_inline)) inline unsigned FieldOf(void* palette,
                                                       unsigned name) {
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(name));
    void* const found = ::nfs::Named<LookupFn>(&::nfs::car::Lookup_739730)(
        palette, reinterpret_cast<void*>(key), nullptr);
    if (found == nullptr) {
        return 0u;
    }
    return At<unsigned>(found, 0x4);
}

}  // namespace

int CompositeWheel(void* table, void* firstName, void* secondName,
                              void* thirdName, unsigned index) {
    void* const first =
        ::nfs::CodeAt<ResolveFn>(0x00503400u)(firstName, 0, 0);
    if (first == nullptr) {
        return 1;
    }

    // 0x00749A29: the mode is settled before the other two are resolved.
    const bool masked = At<unsigned char>(first, 0x4a) == 0x20u;

    void* const second =
        ::nfs::CodeAt<ResolveFn>(0x00503400u)(secondName, 0, 0);
    void* const third =
        ::nfs::CodeAt<ResolveFn>(0x00503400u)(thirdName, 0, 0);
    if (second == nullptr || third == nullptr) {
        return 0;
    }

    unsigned style = 0xffffffffu;
    void* const palette = At<void*>(table, 0x48u + index * 4u);
    if (palette != nullptr) {
        const unsigned red = FieldOf(palette, NFS_AT(rdata_008A15D0));    // "RED"
        const unsigned green = FieldOf(palette, NFS_AT(rdata_008A15C8));  // "GREEN"
        const unsigned blue = FieldOf(palette, NFS_AT(rdata_008A15C0));   // "BLUE"
        const unsigned gloss = FieldOf(palette, NFS_AT(rdata_008B4C58));  // "GLOSS"
        style = ((((gloss << 8) | blue) << 8 | green) << 8) | red;
    }

    if (masked) {
        if (At<unsigned char>(second, 0x4a) != 0x20u ||
            At<unsigned char>(third, 0x4a) != 0x20u) {
            return 0;
        }
    } else {
        if (At<unsigned char>(second, 0x4a) == 0x20u ||
            At<unsigned char>(third, 0x4a) == 0x20u) {
            return 0;
        }
    }

    const unsigned short width = At<unsigned short>(first, 0x44);
    if (width != At<unsigned short>(second, 0x44) ||
        width != At<unsigned short>(third, 0x44)) {
        return 0;
    }
    const unsigned short height = At<unsigned short>(first, 0x46);
    if (height != At<unsigned short>(second, 0x46) ||
        height != At<unsigned short>(third, 0x46)) {
        return 0;
    }

    if (masked) {
        return ::nfs::Named<BlendFn>(&::nfs::math::CompositeWheel32)(first, second, third,
                                                       style);
    }
    return ::nfs::CodeAt<BlendFn>(0x0073b470u)(first, second, third, style);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00749a00, nfs::frontend::CompositeWheel);
NFS_DIAGNOSTIC_CODE(0x00749a00, nfs::frontend::CompositeWheel);
