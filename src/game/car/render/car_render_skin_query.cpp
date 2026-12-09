#include "game/attrib/database/attribute_entries.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using HashNameFn = unsigned(const char*);
using BindFn = void* NFS_THISCALL(void*, unsigned, int, int);
using ReleaseFn = void NFS_THISCALL(void*);

// The native frame lends one uninitialized 0x14-byte collection handle.
struct SkinQuery {
    attrib::CollectionHandle handle;
    const char* record;
    unsigned char result;
    volatile bool cleanupCredit;

    static void Read(void* payload) {
        auto& query = *static_cast<SkinQuery*>(payload);
        const unsigned key = CodeAt<HashNameFn>(0x004549b0u)(query.record);
        CodeAt<BindFn>(0x00470730u)(&query.handle, key, 0, 0);
        query.cleanupCredit = true;
        void* value = ::nfs::attrib::GetValuePtr(
            &query.handle, 0xd9102c65u, 0);
        if (value == nullptr) {
            value = ::nfs::attrib::DefaultValuePtr(1);
        }
        const unsigned char answer = *static_cast<const unsigned char*>(value);
        // Native state becomes -1 before the ordinary release callback.
        query.cleanupCredit = false;
        ::nfs::attrib::HandleRelease(&query.handle);
        query.result = answer;
    }

    static void Unwind(void* payload) {
        auto& query = *static_cast<SkinQuery*>(payload);
        if (query.cleanupCredit) {
            query.cleanupCredit = false;
            // The single native state0 action is distinct from normal release.
            CodeAt<ReleaseFn>(0x00467d40u)(&query.handle);
        }
    }
};

// The unchanged copied unwind map still names this original-frame action.
__attribute__((naked, used)) void LegacySkinQueryCleanup() {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        NFS_ASM_ENTRY(8916176)
        "lea ecx, [ebp - 0x20]\n\t"
        "jmp " NFS_ASM_CODE(4619584) "\n\t"
        ".att_syntax prefix");
}
}  // namespace

// 0x00748230. Keep the original IMUL/ADD modulo-32 address and zero gate.
unsigned char CarRenderRecordCatalog::IsSkinned(int record) {
    const unsigned base = *reinterpret_cast<const unsigned*>(NFS_AT(bss_009B09D8));
    const unsigned address = base + static_cast<unsigned>(record) * 0xd0u;
    if (address == 0u) {
        return 0;
    }
    SkinQuery query;
    query.record = reinterpret_cast<const char*>(address);
    query.cleanupCredit = false;
    platform::RunWithRuntimeCleanup(SkinQuery::Read, SkinQuery::Unwind, &query);
    return query.result;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00748230, nfs::car::CarRenderRecordCatalog::IsSkinned);
NFS_DIAGNOSTIC_CODE(0x00748230, nfs::car::CarRenderRecordCatalog::IsSkinned);
