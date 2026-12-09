#include "game/anim/resources/fixed_animation_kinds.h"

#include <cstddef>

#include "core/hook.h"
#include "core/original.h"
#include "game/array/element_lifetime.h"
#include "game/runtime/exit_registry.h"
#include "game/anim/original_data/objects.h"

namespace nfs::anim {
namespace {

static_assert(sizeof(FixedAnimationKind) == 0x0c);
static_assert(offsetof(FixedAnimationKind, unknown04) == 0x04);
static_assert(offsetof(FixedAnimationKind, code) == 0x0a);

constexpr unsigned short kFpsCode = 1;
constexpr int kStorageCount = 2;

FixedAnimationKind* Storage() {
    auto* table = reinterpret_cast<FixedAnimationKind*>(NFS_AT(data_008EE540));
    // Keep the base label visible to the original-data checker.
    asm("" : "+r"(table));
    return table;
}

bool NamesMatch(const char* left, const char* right) {
    while (*left == *right) {
        if (*left == '\0') {
            return true;
        }
        ++left;
        ++right;
    }
    return false;
}

}  // namespace

// 0x0048EC10. The records have no per-entry cleanup.
void NFS_THISCALL DestroyFixedAnimationKind(void*) {}

FixedAnimationKind* FixedAnimationKinds::At(unsigned short code) {
    return code == kFpsCode ? Storage() + code : nullptr;
}

FixedAnimationKind* FixedAnimationKinds::Find(const char* name) {
    auto* const entry = Storage() + kFpsCode;
    return NamesMatch(name, entry->name) ? entry : nullptr;
}

// 0x008851E0, startup slot 0x008EA208. The original copies the word below
// the incoming frame before changing ESP, then returns atexit's status.
__attribute__((naked, noipa)) int FixedAnimationKinds::Initialize() {
    asm volatile(
        "movw -8(%%esp), %%ax\n\t"
        "subl $12, %%esp\n\t"
        "pushl $%c[release]\n\t"
        "movw %%ax, " NFS_ASM_AT(data_008EE550, +0x0, 0x008ee550) "\n\t"
        "call %c[register_at_exit]\n\t"
        "addl $16, %%esp\n\t"
        "ret"
        :
        : [release] "i"(&FixedAnimationKinds::Release),
          [register_at_exit] "i"(&runtime::ExitRegistry::RegisterAtExit));
}

void FixedAnimationKinds::Release() {
    array::DestroyElements(Storage(), sizeof(FixedAnimationKind), kStorageCount,
                           DestroyFixedAnimationKind);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0048ec10, nfs::anim::DestroyFixedAnimationKind);
NFS_DIAGNOSTIC_CODE(0x0048ec10, nfs::anim::DestroyFixedAnimationKind);
NFS_BIND_CODE(0x0048ec50, nfs::anim::FixedAnimationKinds::At);
NFS_DIAGNOSTIC_CODE(0x0048ec50, nfs::anim::FixedAnimationKinds::At);
NFS_BIND_CODE(0x0048ec70, nfs::anim::FixedAnimationKinds::Find);
NFS_DIAGNOSTIC_CODE(0x0048ec70, nfs::anim::FixedAnimationKinds::Find);
NFS_BIND_CODE(0x008851e0, nfs::anim::FixedAnimationKinds::Initialize);
NFS_DIAGNOSTIC_CODE(0x008851e0, nfs::anim::FixedAnimationKinds::Initialize);
NFS_BIND_CODE(0x0088e090, nfs::anim::FixedAnimationKinds::Release);
NFS_DIAGNOSTIC_CODE(0x0088e090, nfs::anim::FixedAnimationKinds::Release);
