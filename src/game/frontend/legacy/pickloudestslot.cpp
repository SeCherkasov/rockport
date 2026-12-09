#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PickLoudestSlot, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00599C50. Walks the two hundred slots of the table that begins at the
// object itself and answers with whatever 0x00591160 makes of the loudest of
// them. Loudness is the sum of the two words at +0x14 and +0x16 of the record
// the slot names; the record lives in a second table of 0x38-byte entries at
// +0x8728, and the byte at +0x11 of the slot is its index.
//
// Both of the guards the original wrote around the pointer arithmetic --
// "index below two hundred" on the slot and "record not null" -- cannot fire
// inside the loop that carries them. They are written out nowhere here; the
// walk itself is what bounds the first, and the second is an address that is
// never zero.
void* NFS_THISCALL PickLoudestSlot_599c50(void* self) {
    void* answer = nullptr;
    unsigned loudest = 0u;
    unsigned char* slot = static_cast<unsigned char*>(self);

    for (int i = 0; i < 200; ++i, slot += 0x14) {
        if (At<int>(slot, 0x00) == -1) {
            continue;
        }
        const unsigned kind = At<unsigned>(slot, 0x0c) & 0x000f0002u;
        if ((kind & 0xffff0000u) == 0u) {
            continue;
        }
        if ((kind & 0x0000ffffu) == 0u) {
            continue;
        }
        const unsigned char which = At<unsigned char>(slot, 0x11);
        if (which > 0x19u) {
            continue;
        }

        const unsigned char* record = static_cast<unsigned char*>(self) +
                                      0x8728u + static_cast<unsigned>(which) * 0x38u;
        if (At<unsigned char>(record, 0x00) == 0xffu) {
            continue;
        }

        const unsigned loudness = static_cast<unsigned>(At<unsigned short>(record, 0x16)) +
                                  static_cast<unsigned>(At<unsigned short>(record, 0x14));
        if (loudness <= loudest) {
            continue;
        }
        loudest = loudness;
        answer = ::nfs::CodeAt<void* NFS_THISCALL(void*)>(0x00591160u)(slot);
    }
    return answer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00599c50, nfs::frontend::PickLoudestSlot_599c50);
NFS_DIAGNOSTIC_CODE(0x00599c50, nfs::frontend::PickLoudestSlot_599c50);
