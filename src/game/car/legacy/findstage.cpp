#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "game/car/parts/carpart.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b16 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b16


namespace nfs::car {

// =========================================================== unknown ====

using nfs::b16::At;
using nfs::b16::Global;

// 0x00739940. Eighty-four records of 0xD0 bytes from 0x009B09D8; the key is
// compared against +0x50 of each, and the record itself -- not +0x50 -- comes
// back.
void* FindStage_739940(void* key) {
    char* const base = Global<char*>(NFS_AT(bss_009B09D8));
    for (int index = 0; index < 0x54; ++index) {
        char* const record = base + index * 0xd0;
        if (At<void*>(record, 0x50) == key) {
            return record;
        }
    }
    return nullptr;
}

// 0x00739730, 15 callers. Two searches over one short index list, in this
// order and with these two different arguments -- the second argument drives
// the first search and the first argument drives the second.
//
// The list hangs at +0x14 of the object behind 0x009B09D4 and is addressed by
// the slot word at +0xA; its first entry is the length and the entries after
// it index the eight-byte records at +0x1C.
//
// One thing about the first search has to be copied and not improved. The
// index is stepped BEFORE the match is tested, and the caller then treats
// "index equals length" as failure -- so matching the LAST entry of the list
// answers null, exactly as matching nothing does.
void* NFS_THISCALL Lookup_739730(void* self, void* first, void* second) {
    const unsigned short slot = static_cast<unsigned short>(static_cast<const ::nfs::car::CarPart*>(self)->field_a);
    if (slot == 0xffffu) {
        return nullptr;
    }

    void* const owner = ::nfs::world::VehiclePartRegistry().registry;
    const short* const list = reinterpret_cast<const short*>(
        At<char*>(owner, 0x14) + slot * 2u);
    const int count = list[0];

    int index = 0;
    if (second != nullptr) {
        if (count > 0) {
            char* const records = At<char*>(owner, 0x1c);
            do {
                char* const entry = records + list[index + 1] * 8;
                ++index;
                if (second == entry) {
                    break;
                }
            } while (index < count);
        }
        if (index == count) {
            return nullptr;
        }
    }
    if (index >= count) {
        return nullptr;
    }

    char* const records = At<char*>(owner, 0x1c);
    for (;;) {
        char* const entry = records + list[index + 1] * 8;
        if (first == nullptr || At<void*>(entry, 0) == first) {
            return entry;
        }
        ++index;
        if (index >= count) {
            return nullptr;
        }
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00739940, nfs::car::FindStage_739940);
NFS_DIAGNOSTIC_CODE(0x00739940, nfs::car::FindStage_739940);
NFS_BIND_CODE(0x00739730, nfs::car::Lookup_739730);
NFS_DIAGNOSTIC_CODE(0x00739730, nfs::car::Lookup_739730);
NFS_BIND_CODE(0x007397c0, nfs::car::Lookup_739730);
NFS_DIAGNOSTIC_CODE(0x007397c0, nfs::car::Lookup_739730);
NFS_BIND_CODE(0x00468300, nfs::car::FindStage_739940);
NFS_DIAGNOSTIC_CODE(0x00468300, nfs::car::FindStage_739940);
