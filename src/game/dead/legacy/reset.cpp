#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::dead {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006BCC80. Reset the record. Two words come in on the stack and neither is
// read; they are named nothing for that reason.
void NFS_THISCALL Reset_6bcc80(void* self, unsigned, unsigned) {
    At<unsigned>(self, 0xc) = 0xffffffffu;
    At<unsigned>(self, 0x4) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    At<unsigned short>(self, 0x1a) = 0u;
    At<unsigned short>(self, 0x1c) = 0u;
    At<unsigned short>(self, 0x1e) = 0xau;
}

// 0x006BEBA0. The same permutation of a word already in hand, appended at
// +0x10 of the next 0x18-byte record of the list at 0x00982AC4.
void eAddColour(unsigned value) {
    const unsigned packed = ((value >> 24) << 24) |
                            ((value & 0xffu) << 16) |
                            (((value >> 8) & 0xffu) << 8) |
                            ((value >> 16) & 0xffu);
    const unsigned count = NFS_OBJ(bss_00982AD8);
    unsigned char* const base = Global<unsigned char*>(NFS_AT(bss_00982AC4));
    *reinterpret_cast<unsigned*>(base + count * 0x18u + 0x10u) = packed;
    NFS_OBJ(bss_00982AD8) = count + 1u;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x006bcc80, nfs::dead::Reset_6bcc80);
NFS_DIAGNOSTIC_CODE(0x006bcc80, nfs::dead::Reset_6bcc80);
NFS_BIND_CODE(0x006beba0, nfs::dead::eAddColour);
NFS_DIAGNOSTIC_CODE(0x006beba0, nfs::dead::eAddColour);
