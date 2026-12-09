#pragma once

#include "game/runtime/exceptions/exception_type_metadata.h"

#include <cstddef>
#include <cstdint>

namespace nfs::runtime {

// The x86 native RTTI format stores absolute pointers. Type descriptor
// identity is shared with the exception search and the owning vtables.
struct RttiBaseClass {
    const void* type;
    std::uint32_t containedBases;
    ExceptionMemberDisplacement displacement;
    std::uint32_t attributes;
};

struct RttiHierarchy {
    std::uint32_t signature;
    std::uint32_t attributes;
    std::uint32_t baseCount;
    const RttiBaseClass* const* bases;
};

struct RttiCompleteObjectLocator {
    std::uint32_t signature;
    std::uint32_t objectOffset;
    std::uint32_t constructorOffset;
    const void* type;
    const RttiHierarchy* hierarchy;
};

template <unsigned BaseCount>
struct RttiClass {
    RttiBaseClass base;
    const RttiBaseClass* bases[BaseCount];
    std::uint32_t padding;
    RttiHierarchy hierarchy;
    RttiCompleteObjectLocator locator;
};

struct ExceptionRttiGraph {
    char originalDebugPath[0x3c];
    RttiClass<1> exception;
    RttiClass<2> badCast;
    RttiClass<2> badTypeId;
    RttiClass<3> nonRttiObject;
    RttiClass<1> typeInfo;
    RttiBaseClass logicErrorBase;
    RttiClass<3> lengthError;
    const RttiBaseClass* logicErrorBases[2];
    std::uint32_t logicErrorPadding;
    RttiHierarchy logicErrorHierarchy;
    RttiCompleteObjectLocator logicErrorLocator;
    RttiClass<3> outOfRange;
    std::uint32_t trailingPadding[4];
};

static_assert(sizeof(RttiBaseClass) == 0x18);
static_assert(sizeof(RttiHierarchy) == 0x10);
static_assert(sizeof(RttiCompleteObjectLocator) == 0x14);
static_assert(offsetof(RttiCompleteObjectLocator, type) == 0x0c);
static_assert(sizeof(ExceptionRttiGraph) == 0x290);
static_assert(alignof(ExceptionRttiGraph) == 4);

// Vtables in other modules use these original locator offsets.
static_assert(offsetof(ExceptionRttiGraph, exception.locator) == 0x6c);
static_assert(offsetof(ExceptionRttiGraph, badCast.locator) == 0xb4);
static_assert(offsetof(ExceptionRttiGraph, badTypeId.locator) == 0xfc);
static_assert(offsetof(ExceptionRttiGraph, nonRttiObject.locator) == 0x148);
static_assert(offsetof(ExceptionRttiGraph, typeInfo.locator) == 0x18c);
static_assert(offsetof(ExceptionRttiGraph, lengthError.locator) == 0x1f0);
static_assert(offsetof(ExceptionRttiGraph, logicErrorLocator) == 0x220);
static_assert(offsetof(ExceptionRttiGraph, outOfRange.locator) == 0x26c);

// The original graph starts four bytes past a 16-byte boundary. Keep that
// placement for binary comparison while using ordinary read-only storage.
struct alignas(16) ExceptionRttiStorage {
    std::uint32_t alignmentPadding;
    ExceptionRttiGraph graph;
};
static_assert(offsetof(ExceptionRttiStorage, graph) == 4);

extern "C" const ExceptionRttiStorage exceptionRttiStorage __asm__("nfs_runtime_exception_rtti");
inline constexpr const ExceptionRttiGraph& exceptionRttiGraph = exceptionRttiStorage.graph;

// Some copied vtable layouts store metadata references as mutable void*.
// The native locator itself remains read-only.
constexpr RttiCompleteObjectLocator* VtableLocatorPointer(
    const RttiCompleteObjectLocator& locator) {
    return const_cast<RttiCompleteObjectLocator*>(&locator);
}

}  // namespace nfs::runtime
