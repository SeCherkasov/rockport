#include "game/sim/interface_index_storage.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/attrib/vehicle/camera_mode_availability.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"
#include "platform/runtime_cleanup.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashStringLower(const char*); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::car { void* FindStage_739940(void*); }
namespace nfs::attrib {
struct Lookup_470730;
struct Lookup_4707e0;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKey(
    CollectionHandle*, unsigned, unsigned, void*);

namespace {
constexpr unsigned kDefault = 0xeec2271au;
constexpr unsigned kReferences[7] = {
    0x585517f3u, 0xd74c1435u, 0x0c2da793u, 0xccf03cb3u,
    0x10204a90u, 0x4b675dc8u, 0xd76a6fadu
};
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* EmptyText() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }
}

struct CameraModeAvailability::Query {
    const volatile unsigned* mode;
    CollectionHandle vehicle;
    CollectionHandle camera;
    volatile int stage;
    unsigned char result;
};

__attribute__((naked)) unsigned char CameraModeAvailability::IsAllowed(unsigned) {
    __asm__ volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\tcall %P0\n\t"
        "addl $4,%%esp\n\tret"
        : : "i"(&ReadBorrowed) : "memory");
}

unsigned char CameraModeAvailability::ReadBorrowed(const volatile unsigned* mode) {
    Query query;
    query.mode = mode;
    query.stage = -1;
    platform::RunWithRuntimeCleanup(&Complete, &ReleaseOnUnwind, &query);
    return query.result;
}

void CameraModeAvailability::RefreshModelKey(unsigned modelPresent) {
    if (modelPresent == 0) return;
    void* const source = *reinterpret_cast<void* volatile*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    void* const inner = At<void*>(source, 0);
    if (inner == nullptr) return;
    using Ask = void* NFS_THISCALL(void*);
    auto* const table = At<unsigned char*>(inner, 0);
    void* const answer = (*reinterpret_cast<Ask**>(table + 4))(inner);
    if (answer != nullptr) return;

    // Retail deliberately dereferences the null answer on this branch.
    // Keep its polarity and zero receiver instead of adding a recovery policy.
    auto* const nullTable = At<unsigned char*>(Opaque(answer), 0);
    void* const holder = (*reinterpret_cast<Ask**>(nullTable + 0x44))(nullptr);
    void* model = GetValuePtr(holder, 0x9047c9e0u, 0);
    if (model == nullptr) model = DefaultValuePtr(0x10);
    const unsigned stamp = At<unsigned>(model, 8);
    auto& cachedStamp = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091DCAC));
    if (stamp == cachedStamp) return;
    const char* name = At<const char*>(model, 0xc);
    cachedStamp = stamp;
    if (name == nullptr) name = EmptyText();
    void* text = car::FindStage_739940(reinterpret_cast<void*>(str::Hash(name)));
    if (text == nullptr) text = const_cast<char*>(EmptyText());
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091DCA8)) =
        HashStringLower(static_cast<const char*>(text));
}

void CameraModeAvailability::Complete(void* payload) {
    auto& query = *static_cast<Query*>(payload);
    HandleBindByKey<Lookup_470730>(&query.vehicle, kDefault, 0, nullptr);
    const unsigned modelPresent = *reinterpret_cast<volatile unsigned*>(
        ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset));
    query.stage = 0;
    RefreshModelKey(modelPresent);
    const unsigned vehicleKey = *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091DCA8));
    query.vehicle.SetCollection(FindCollectionOrDefault(0xa5b543b7u, vehicleKey));
    HandleBindByKey<Lookup_4707e0>(&query.camera, kDefault, 0, nullptr);
    const unsigned mode = *query.mode;
    __asm__ volatile("" : : : "memory");
    query.stage = 1;
    if (mode > 6u) {
        query.camera.SetCollection(FindCollection(0x93c171e4u, kDefault));
    } else {
        void* reference = query.vehicle.ValuePointer(kReferences[mode], 0);
        if (reference == nullptr) reference = DefaultValuePtr(0xc);
        CollectionHandle::SetReference(&query.camera, static_cast<CollectionRef*>(reference));
    }
    const unsigned index = ::nfs::render::SceneViewLayout::RequestedCameraMode() == 3 ? 1u : 0u;
    void* const data = reinterpret_cast<void*>(static_cast<volatile CollectionHandle&>(query.camera).base);
    const auto* const values = reinterpret_cast<const Array*>(reinterpret_cast<unsigned>(data) + 0x6eu);
    const auto* const answer = index < values->Count()
        ? reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned>(data) + index + 0x76u)
        : static_cast<const unsigned char*>(DefaultValuePtr(1));
    query.result = *static_cast<const volatile unsigned char*>(answer);
    query.stage = 0;
    query.camera.Release();
    query.stage = -1;
    query.vehicle.Release();
}

void CameraModeAvailability::ReleaseOnUnwind(void* payload) {
    auto& query = *static_cast<Query*>(payload);
    const int stage = query.stage;
    query.stage = stage - 1;
    if (stage == 1) {
        // A second exception during camera release still owes vehicle release.
        platform::RunWithRuntimeCleanup(
            [](void* value) { static_cast<Query*>(value)->camera.Release(); },
            &ReleaseOnUnwind, &query);
        ReleaseOnUnwind(&query);
    } else if (stage == 0) {
        query.vehicle.Release();
    }
}

}  // namespace nfs::attrib
