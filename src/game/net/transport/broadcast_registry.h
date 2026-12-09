#pragma once

#include <cstdint>

namespace nfs::net {

// The LAN service registry. Handles are acquired through the native shared
// service; callers do not allocate or copy the record.
class BroadcastRegistry {
public:
    __attribute__((noipa, force_align_arg_pointer))
    static BroadcastRegistry* Acquire(int requestedEntries);
    __attribute__((noipa, force_align_arg_pointer))
    static int ClearEntry(BroadcastRegistry* registry, const char* name, const char* kind);
    __attribute__((noipa, force_align_arg_pointer))
    static int FormatRecords(BroadcastRegistry* registry, const char* name, const char* kind,
                             char* output, int capacity, int includeInactive);
    __attribute__((noipa, force_align_arg_pointer))
    static std::uint32_t FindValue(const BroadcastRegistry* registry, const char* name,
                                   const char* kind, std::uint32_t* relatedValue,
                                   std::uint32_t fallback);

private:
    BroadcastRegistry() = delete;
};

}  // namespace nfs::net
