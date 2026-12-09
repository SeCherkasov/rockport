#include "game/frontend/online/frontend_startup.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/frontend/storage/frontend_heap.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/engine/frontend_controller.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
#include <cstddef>

namespace nfs::frontend { void* NFS_THISCALL Construct_591af0(void* self); }
namespace nfs::shape20 { template <unsigned Size, auto Global> void AllocGlobal(); }
namespace nfs::sweep18 { void InitStrings_5435d0(); }

namespace nfs::frontend {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Only these bytes are initialized by 54EB0D; padding remains untouched.
struct StartupServiceRecord {
    unsigned table;
    unsigned char field_4;
    unsigned char unk_5[3];
    unsigned field_8;
};
static_assert(sizeof(StartupServiceRecord) == 0xc);
static_assert(offsetof(StartupServiceRecord, field_4) == 4);
static_assert(offsetof(StartupServiceRecord, field_8) == 8);

void CreateStartupRecord() {
    auto* const record = static_cast<StartupServiceRecord*>(memory::runtime::Allocate(0xc));
    if (record != nullptr) {
        auto* const fields = static_cast<volatile StartupServiceRecord*>(record);
        fields->table = NFS_AT(rdata_0089B438);
        fields->field_4 = 1;
        fields->field_8 = 0;
    }
    NFS_OBJ(bss_0091CAD4) = record;
}

struct ScreenConstruction {
    void* pending;
    void* result;
};
void ConstructScreens(void* payload) {
    auto& construction = *static_cast<ScreenConstruction*>(payload);
    construction.result = Construct_591af0(construction.pending);
    construction.pending = nullptr;
}
void ReleasePendingScreens(void* payload) {
    auto& construction = *static_cast<ScreenConstruction*>(payload);
    if (construction.pending != nullptr) memory::runtime::Release(construction.pending);
}
void CreateScreens() {
    ScreenConstruction construction{memory::runtime::Allocate(0x7bd0), nullptr};
    if (construction.pending != nullptr) {
        // The native state0 unwind frees the raw block only while its
        // constructor is active. A completed screen set is published below.
        platform::RunWithRuntimeCleanup(ConstructScreens, ReleasePendingScreens, &construction);
    }
    NFS_OBJ(bss_0091CFA8) = construction.result;
}
}

RivalCareerFlow* FrontendStartup::Initialize() {
    FEManager::EnsureCreated();
    FrontEndHeap::Open();
    shape20::AllocGlobal<0x2cu, NFS_COPY_LOCATION(bss_0091CF5C)>();
    shape20::AllocGlobal<0x3cu, NFS_COPY_LOCATION(bss_0091CF54)>();
    shape20::AllocGlobal<0x38u, NFS_COPY_LOCATION(bss_0091CF64)>();
    shape20::AllocGlobal<0x30u, NFS_COPY_LOCATION(bss_0091CF2C)>();
    CreateStartupRecord();
    ChoppedMinimapCache::EnsureShared();
    FEController::EnsureCreated();
    CreateScreens();
    sweep18::InitStrings_5435d0();
    FEManager::Current()->SetGarageType(1);
    return RivalCareerFlow::CreateShared();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054ea80, nfs::frontend::FrontendStartup::Initialize);
NFS_DIAGNOSTIC_CODE(0x0054ea80, nfs::frontend::FrontendStartup::Initialize);
