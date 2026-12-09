#pragma once

#include <cstddef>

namespace nfs::car {

// The 22 records at 0x00905958 include the empty-name terminator.
inline constexpr unsigned kCarLightDefinitionCount = 22;

struct __attribute__((may_alias)) CarLightDefinition {
    volatile unsigned flags;
    unsigned unk_04;
    volatile unsigned hash64Low;
    volatile unsigned hash64High;
    volatile unsigned nameHash;
    const char* volatile name;
    volatile unsigned unk_18;
    unsigned unk_1c;
};
static_assert(sizeof(CarLightDefinition) == 0x20);
static_assert(offsetof(CarLightDefinition, flags) == 0x00);
static_assert(offsetof(CarLightDefinition, hash64Low) == 0x08);
static_assert(offsetof(CarLightDefinition, hash64High) == 0x0c);
static_assert(offsetof(CarLightDefinition, nameHash) == 0x10);
static_assert(offsetof(CarLightDefinition, name) == 0x14);
static_assert(offsetof(CarLightDefinition, unk_18) == 0x18);

class CarLightDefinitions {
public:
    static void Initialize();
    static CarLightDefinition* Records();
};

}  // namespace nfs::car
