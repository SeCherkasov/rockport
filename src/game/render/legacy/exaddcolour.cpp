#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include <cstdarg>
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep12 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006BEC70, cdecl. Swaps the top and bottom bytes of a packed colour word
// (bytes 3,2,1,0 -> 3,0,1,2, i.e. red/blue swap with the other two bytes
// untouched) and appends it to the 0x18-byte-stride array at
// ds:0x982AC4[counter], counter at ds:0x982AD8. Derived register by
// register from the disassembler's shr/movzx/shl/or chain, then folded to
// the equivalent mask-and-shift form once every byte's origin was checked.
void exAddColour(unsigned value) {
    const unsigned swapped = (value & 0xff00ff00u) |
                              ((value & 0x00ff0000u) >> 16) |
                              ((value & 0x000000ffu) << 16);
    unsigned char* const base = Global<unsigned char*>(NFS_AT(bss_00982AC4));
    unsigned& counter = NFS_OBJ(bss_00982AD8);
    *reinterpret_cast<unsigned*>(base + counter * 0x18u + 0x10u) = swapped;
    ++counter;
}

// 0x006BEDC0, thiscall. `ret 0x4` pops a stack argument the body never
// reads; it is a plain accessor for the field at +0x74.
unsigned NFS_THISCALL GetFieldAt0x74_bedc0(void* self, unsigned /*unused*/) {
    return At<unsigned>(self, 0x74u);
}

}  // namespace nfs::sweep12

NFS_BIND_CODE(0x006bec70, nfs::sweep12::exAddColour);
NFS_DIAGNOSTIC_CODE(0x006bec70, nfs::sweep12::exAddColour);
NFS_BIND_CODE(0x006bedc0, nfs::sweep12::GetFieldAt0x74_bedc0);
NFS_DIAGNOSTIC_CODE(0x006bedc0, nfs::sweep12::GetFieldAt0x74_bedc0);
