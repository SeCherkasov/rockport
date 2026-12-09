#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speech_code_groups.h"
#include "game/audio/speech/speech_code_group_lists.h"
#include "game/memory/byte_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using GiveBackFn = void(void* entry);

constexpr unsigned kTagAt = 0x8u;

// A borrowed range and its live cursor; no complete request layout is needed.
struct CodeGroupRemoval {
    unsigned list;
    const unsigned& tag;
    void** cursor;

    bool RemoveMatching();
    void RemoveCurrent(void* entry);
};

void CodeGroupRemoval::RemoveCurrent(void* entry) {
    ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(entry);
    ::nfs::Named<GiveBackFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(entry);

    void** const end = At<void**>(reinterpret_cast<void*>(list), 0x4);
    const unsigned tail = static_cast<unsigned>(end - (cursor + 1)) * 4u;
    ::nfs::memory::Copy(cursor, cursor + 1, tail);
    At<void**>(reinterpret_cast<void*>(list), 0x4) = end - 1;
}

bool CodeGroupRemoval::RemoveMatching() {
    void** const begin = At<void**>(reinterpret_cast<void*>(list), 0x0);
    if (begin == nullptr) {
        return false;
    }

    // Keep the native zero-length test, including the below-begin case.
    void** const first_end = At<void**>(reinterpret_cast<void*>(list), 0x4);
    if (first_end - begin == 0) {
        return false;
    }

    cursor = begin;
    if (cursor == At<void**>(reinterpret_cast<void*>(list), 0x4)) {
        return false;
    }

    bool dropped = false;
    do {
        void* const entry = *cursor;
        if (At<unsigned>(entry, kTagAt) == tag) {
            RemoveCurrent(entry);
            dropped = true;
        } else {
            ++cursor;
        }
    } while (cursor != At<void**>(reinterpret_cast<void*>(list), 0x4));
    return dropped;
}

} // namespace

bool SpeechCodeGroups::RemoveCode(unsigned code) {
    bool dropped = false;
    for (unsigned index = 0; index < SpeechCodeGroupListCount; ++index) {
        CodeGroupRemoval group{SpeechCodeGroupFirstSlot(index), code, nullptr};
        if (group.RemoveMatching()) {
            dropped = true;
        }
    }
    return dropped;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0070c520, nfs::audio::SpeechCodeGroups::RemoveCode);
NFS_DIAGNOSTIC_CODE(0x0070c520, nfs::audio::SpeechCodeGroups::RemoveCode);
