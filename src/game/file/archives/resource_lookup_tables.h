#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::file {

struct ReplayRecord {
    std::uint32_t tag;
    const char* name;
    signed char mode;
    unsigned char skip;
    unsigned char unk_0a[2];
};
static_assert(sizeof(ReplayRecord) == 0x0c);
static_assert(offsetof(ReplayRecord, name) == 4);
static_assert(offsetof(ReplayRecord, mode) == 8);
static_assert(offsetof(ReplayRecord, skip) == 9);

inline constexpr unsigned kReplayRecordCount = 14;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ReplayRecord replayRecords[kReplayRecordCount];
#endif

inline unsigned ReplayRecordAddress(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const unsigned base = reinterpret_cast<unsigned>(replayRecords);
#else
    const unsigned base = 0x008f8060u;
#endif
    // The legacy entry points do not validate the index.
    return base + index * sizeof(ReplayRecord);
}

}  // namespace nfs::file
