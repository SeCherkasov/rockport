#pragma once

#include <cstddef>

namespace nfs::anim {
struct AnimationPartEntries;

// Embedded at +20 in animation controllers. Allocation extents belong to the
// skeleton and the two allocators, rather than this observed prefix.
struct __attribute__((may_alias)) CAnimPart {
    union { void* volatile skeleton; void* volatile field_0; };
    union { unsigned* volatile pose; void* volatile field_4; };
    union { unsigned volatile poseWords; unsigned volatile field_8; };
    union { void* volatile matrices; void* volatile field_c; };
    union { unsigned volatile boneCount; unsigned volatile field_10; };

    int Initialize(void* skeleton);
    void Release();

private:
    friend struct AnimationPartEntries;
    int InitializeArgument(void* const volatile& skeleton);
    void ReleaseStorage();
};
static_assert(sizeof(CAnimPart) == 0x14);
static_assert(offsetof(CAnimPart, field_0) == 0);
static_assert(offsetof(CAnimPart, field_4) == 4);
static_assert(offsetof(CAnimPart, field_8) == 8);
static_assert(offsetof(CAnimPart, field_c) == 0xc);
static_assert(offsetof(CAnimPart, field_10) == 0x10);
}  // namespace nfs::anim
