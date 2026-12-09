#include "game/egami/shape_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/thread/cooperative_timer_storage.h"
#include <cstddef>

namespace nfs::egami {
namespace {
enum class TagKind : unsigned {
    Name = 1, Alignment = 2, SecondaryAlignment = 3,
    User = 4, SourceFile = 5, SourceLine = 6
};
struct AllocationTag {
    TagKind kind;
    unsigned value;
    AllocationTag* next;
};
static_assert(offsetof(AllocationTag, value) == 4);
static_assert(offsetof(AllocationTag, next) == 8);
static_assert(sizeof(AllocationTag) == 12);
using AllocateBlock = void* NFS_THISCALL(void*, unsigned, AllocationTag*);
using ReleaseBlock = void NFS_THISCALL(void*, void*, unsigned);
struct __attribute__((may_alias)) AllocatorMethods {
    AllocateBlock* allocate;
    ReleaseBlock* release;
};
struct __attribute__((may_alias)) Allocator {
    AllocatorMethods* methods;
};
static_assert(offsetof(AllocatorMethods, release) == 4);
static_assert(sizeof(AllocatorMethods) == 8);
void*& AllocatorSlot() {
    return thread::cooperative_timer_storage::State().overlap.shapeAllocator;
}
}  // namespace

void* ShapeMemory::InstallAllocator(void* allocator) {
    AllocatorSlot() = allocator;
    return allocator;
}

void* ShapeMemory::Allocate(const char* name, unsigned bytes, unsigned alignment,
                            unsigned alignment2, unsigned tag, const char* file,
                            unsigned line) {
    AllocationTag tags[6];
    tags[0] = {TagKind::SourceLine, line, &tags[1]};
    tags[1] = {TagKind::SourceFile, reinterpret_cast<unsigned>(file), &tags[2]};
    tags[2] = {TagKind::User, tag, &tags[3]};
    tags[3] = {TagKind::SecondaryAlignment, alignment2, &tags[4]};
    tags[4] = {TagKind::Alignment, alignment, &tags[5]};
    tags[5] = {TagKind::Name, reinterpret_cast<unsigned>(name), nullptr};
    auto* const allocator = static_cast<Allocator*>(AllocatorSlot());
    return allocator->methods->allocate(allocator, bytes, tags);
}

void* ShapeMemory::AllocateOwned(const char* name, unsigned bytes,
                                 unsigned alignment, unsigned alignment2,
                                 void* owner, const char* file, unsigned line) {
    return Allocate(name, bytes, alignment, alignment2,
                    reinterpret_cast<unsigned>(owner), file, line);
}

void ShapeMemory::Release(void* block) {
    auto* const allocator = static_cast<Allocator*>(AllocatorSlot());
    allocator->methods->release(allocator, block, 0);
}
}  // namespace nfs::egami

NFS_BIND_CODE(0x007e9410, nfs::egami::ShapeMemory::InstallAllocator);
NFS_DIAGNOSTIC_CODE(0x007e9410, nfs::egami::ShapeMemory::InstallAllocator);
NFS_BIND_CODE(0x007e9430, nfs::egami::ShapeMemory::Allocate);
NFS_DIAGNOSTIC_CODE(0x007e9430, nfs::egami::ShapeMemory::Allocate);
NFS_BIND_CODE(0x007e94c0, nfs::egami::ShapeMemory::Release);
NFS_DIAGNOSTIC_CODE(0x007e94c0, nfs::egami::ShapeMemory::Release);
