#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/file/legacy/file.h"
#include "game/memory/pools/objpool.h"

namespace nfs::sweep23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x0065EB40, 0x0065FAA0. The value behind a key, or nothing. A key and tag
// both zero never exist, and the slot's own +8 pointing at itself means empty.
//
// 0x00708750 is the fourth copy of the body, over the other copy of the probe.
template <unsigned FindSlotAt>
void* NFS_THISCALL FindValue(void* self, unsigned key, unsigned tag) {
    if ((key | tag) == 0) {
        return nullptr;
    }
    const unsigned slot =
        ::nfs::CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(
            FindSlotAt)(self, key, tag);
    if (slot >= At<unsigned>(self, 4)) {
        return nullptr;
    }
    auto* const entry = ::nfs::audio::SpeechCacheSlotAt(At<void*>(self, 0), slot);
    void* const value = entry->entry;
    if (value == entry) {
        return nullptr;
    }
    return value;
}

}  // namespace nfs::sweep23

NFS_BIND_CODE(0x00708750, nfs::sweep23::FindValue<0x00705980u>);
NFS_DIAGNOSTIC_CODE(0x00708750, nfs::sweep23::FindValue<0x00705980u>);
