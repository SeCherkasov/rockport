#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

struct SpeechCodeGroupList {
    const void* descriptor;
    unsigned unk_04;
    void** begin;
    void** end;
    void** capacityEnd;
};
static_assert(sizeof(SpeechCodeGroupList) == 0x14);
static_assert(offsetof(SpeechCodeGroupList, begin) == 0x08);
static_assert(offsetof(SpeechCodeGroupList, end) == 0x0c);
static_assert(offsetof(SpeechCodeGroupList, capacityEnd) == 0x10);

inline constexpr unsigned SpeechCodeGroupListCount = 4;
using SpeechCodeGroupLists = SpeechCodeGroupList[SpeechCodeGroupListCount];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SpeechCodeGroupLists speechCodeGroupLists __asm__("speechCodeGroupLists");
#endif

inline Address SpeechCodeGroupFirstSlot(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<Address>(&speechCodeGroupLists[index].begin);
#else
    const Address table = NFS_AT(bss_00993390);
    return table + index * sizeof(SpeechCodeGroupList) + offsetof(SpeechCodeGroupList, begin);
#endif
}

}  // namespace nfs::audio
