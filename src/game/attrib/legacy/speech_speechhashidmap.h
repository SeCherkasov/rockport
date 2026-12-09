#pragma once

#include <cstddef>

#include "core/original.h"
#include "core/original_data/shared/objects.h"
namespace nfs::attrib {

// Audio constructs and destroys this table, while Attrib supplies its keys.
struct __attribute__((may_alias)) SpeechHashIDMap {
    unsigned dispatch;
    unsigned char* pairs;
    unsigned capacity;
    unsigned count;
    unsigned char unk_10[0x840];
    unsigned secondaryDispatch;

    static unsigned Lookup(unsigned id);

    // Returns zero when there is no pair for the ID.
    static unsigned NFS_THISCALL FindHash(const SpeechHashIDMap* self, unsigned id);
};

static_assert(offsetof(SpeechHashIDMap, pairs) == 0x04);
static_assert(offsetof(SpeechHashIDMap, count) == 0x0c);
static_assert(offsetof(SpeechHashIDMap, secondaryDispatch) == 0x850);
static_assert(sizeof(SpeechHashIDMap) == 0x854);

}  // namespace nfs::attrib

namespace nfs::audio {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern attrib::SpeechHashIDMap speechHashIdMap __asm__("speechHashIdMap");
#endif

[[gnu::always_inline]] inline attrib::SpeechHashIDMap& SharedSpeechHashes() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return speechHashIdMap;
#else
    return *reinterpret_cast<attrib::SpeechHashIDMap*>(0x009933f0u);
#endif
}

}  // namespace nfs::audio

inline unsigned nfs::attrib::SpeechHashIDMap::Lookup(unsigned id) {
    return FindHash(&audio::SharedSpeechHashes(), id);
}
