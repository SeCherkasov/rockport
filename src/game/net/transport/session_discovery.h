#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::net {

class BroadcastRegistry;

// Borrowed transport prefix; the default name starts at +4, with no inferred extent.
struct __attribute__((may_alias)) SessionDiscoveryPrefix {
    unsigned char unk_00[0xa4];
    BroadcastRegistry* registry;

    const char* DefaultName() const { return reinterpret_cast<const char*>(this) + 4; }
};
static_assert(offsetof(SessionDiscoveryPrefix, registry) == 0xa4);
static_assert(sizeof(SessionDiscoveryPrefix) == 0xa8);

class SessionDiscovery final {
public:
    // Native cdecl4. Acquire may change the caller's actual argument cells.
    static int ReadAdvertisements(SessionDiscoveryPrefix*, const char* name,
                                  char* output, int capacity)
        __attribute__((naked, noipa));
    static std::uint32_t ReadAdvertisementValue(SessionDiscoveryPrefix*, const char* name,
                                               const char* kind)
        __attribute__((naked, noipa));

private:
    static int ReadIncoming(const volatile unsigned* actualWords)
        __attribute__((noipa, force_align_arg_pointer));
    static std::uint32_t ReadValueIncoming(const volatile unsigned* actualWords)
        __attribute__((noipa, force_align_arg_pointer));
};

} // namespace nfs::net
