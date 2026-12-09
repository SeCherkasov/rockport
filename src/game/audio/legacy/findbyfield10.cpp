#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/legacy/cstatemgr_base.h"
#include "game/audio/original_data/objects.h"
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

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b16


namespace nfs::audio {

// =========================================================== unknown ====

using nfs::b16::At;
using nfs::b16::Bytes;
using nfs::b16::Global;

// 0x004D9680. Walk the chain at +0x10, linked through +4, for the node whose
// +0x10 is the key.
void* NFS_THISCALL FindByField10_4d9680(void* self, void* key) {
    auto* const stateMgr = static_cast<::nfs::audio::CSTATEMGR_Base*>(self);
    void* node = stateMgr->field_10;
    while (node != nullptr) {
        if (At<void*>(node, 0x10) == key) {
            return node;
        }
        node = At<void*>(node, 4);
    }
    return nullptr;
}

// 0x008293C0. Through the current table at 0x009C2964: its block at +0x18
// holds a count in the byte at +0xD, and the array at +0x34 turns the index
// into a word offset inside that block.
void* SlotOf_8293c0(int index) {
    if (index < 0) {
        return nullptr;
    }
    void* const owner = Global<void*>(::nfs::audio::ActiveBankAddress());
    char* const block = At<char*>(owner, 0x18);
    const int count = At<unsigned char>(block, 0xd);
    if (index >= count) {
        return nullptr;
    }
    const int slot = At<const int*>(owner, 0x34)[index];
    return block + slot * 4;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d9680, nfs::audio::FindByField10_4d9680);
NFS_DIAGNOSTIC_CODE(0x004d9680, nfs::audio::FindByField10_4d9680);

NFS_BIND_CODE(0x008293c0, nfs::audio::SlotOf_8293c0);
NFS_DIAGNOSTIC_CODE(0x008293c0, nfs::audio::SlotOf_8293c0);
