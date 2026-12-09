#include "game/render/models/scene_model.h"
#include "game/render/shaders/shader_registry.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "game/car/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

SceneModel& SceneModel::Sky() {
    return *reinterpret_cast<SceneModel*>(NFS_AT(bss_00986F50));
}

SceneModel& SceneModel::ScaledRecord() {
    return *reinterpret_cast<SceneModel*>(NFS_AT(bss_009B2AC0));
}

SceneModel& SceneModel::DebugLodCube() {
    return *reinterpret_cast<SceneModel*>(NFS_AT(bss_009B0BD8));
}

namespace {
using ModelSlot = SceneModel&();

template <ModelSlot& Get>
void ReleaseStaticModel() {
    Get().Release();
}

template <ModelSlot& Get>
int InitializeStaticModel() {
    Get().ResetBinding();
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseStaticModel<Get>);
}
}  // namespace

// Only this table prefix and the owner field are established by 6D1220.
// The entry stride is native; the other bytes keep their opaque meanings.
struct __attribute__((may_alias)) SceneModelDrawEntry {
    unsigned char unk_00[0x34];
    void* volatile owner;
    unsigned char unk_38[0x30];
};
struct __attribute__((may_alias)) SceneModelEntryBindings {
    unsigned char unk_00[0x10];
    int volatile count;
    SceneModelDrawEntry* volatile entries;
};
static_assert(offsetof(SceneModelDrawEntry, owner) == 0x34);
static_assert(sizeof(SceneModelDrawEntry) == 0x68);
static_assert(offsetof(SceneModelEntryBindings, count) == 0x10);
static_assert(offsetof(SceneModelEntryBindings, entries) == 0x14);

__attribute__((force_align_arg_pointer, noipa))
unsigned long long SceneModel::RebindCurrentEntryOwnerBody(
        SceneModelEntryBindings* bindings) {
    unsigned index = 0;
    unsigned offset = 0;
    for (;;) {
        // These reads belong to each iteration. An entry's publication may
        // alias either the table header or the next global owner value.
        SceneModelDrawEntry* const base = bindings->entries;
        void* const owner = ShaderRegistry::ReadVolatile(21);
        auto* const entry = reinterpret_cast<SceneModelDrawEntry*>(
            reinterpret_cast<unsigned>(base) + offset);
        entry->owner = owner;
        const int freshCount = bindings->count;
        ++index;
        offset += 0x68;
        if (static_cast<int>(index) >= freshCount) break;
    }
    // The raw boundary restores the native final ECX/EDX loop registers;
    // EAX always remains the initially resolved bindings pointer.
    return (static_cast<unsigned long long>(index) << 32) |
           reinterpret_cast<unsigned>(bindings);
}

// The first solid/table loads and the positive-count test precede the two
// actual native saved homes. The C++ loop owns the operation; this boundary
// only preserves those homes, the full reply and the cdecl stack contract.
__attribute__((naked))
void* SceneModel::RebindCurrentEntryOwner(SceneModel*) {
    asm volatile(
        "mov 4(%%esp),%%eax\n\t"
        "mov 12(%%eax),%%eax\n\t"
        "test %%eax,%%eax\n\t"
        "jz 1f\n\t"
        "mov (%%eax),%%eax\n\t"
        "mov 16(%%eax),%%edx\n\t"
        "xor %%ecx,%%ecx\n\t"
        "test %%edx,%%edx\n\t"
        "jle 1f\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "xor %%edx,%%edx\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-12\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "mov %%edx,%%ecx\n\t"
        "imul $104,%%edx,%%edx\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "1:\n\t"
        "ret\n\t"
        : : [body] "i"(&SceneModel::RebindCurrentEntryOwnerBody));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006D1220, nfs::render::SceneModel::RebindCurrentEntryOwner);
NFS_DIAGNOSTIC_CODE(0x006D1220, nfs::render::SceneModel::RebindCurrentEntryOwner);

NFS_BIND_CODE(0x00888d90, nfs::render::InitializeStaticModel<nfs::render::SceneModel::Sky>);
NFS_DIAGNOSTIC_CODE(0x00888d90, nfs::render::InitializeStaticModel<nfs::render::SceneModel::Sky>);
NFS_BIND_CODE(0x0088b750, nfs::render::InitializeStaticModel<nfs::render::SceneModel::ScaledRecord>);
NFS_DIAGNOSTIC_CODE(0x0088b750, nfs::render::InitializeStaticModel<nfs::render::SceneModel::ScaledRecord>);
NFS_BIND_CODE(0x0088b770, nfs::render::InitializeStaticModel<nfs::render::SceneModel::DebugLodCube>);
NFS_DIAGNOSTIC_CODE(0x0088b770, nfs::render::InitializeStaticModel<nfs::render::SceneModel::DebugLodCube>);
