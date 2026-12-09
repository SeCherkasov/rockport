#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/storage/owning_list.h"
#include "game/frontend/engine/fengine.h"
#include "core/fill.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL RegisterWidgetKinds_5bf940(void* registry);

namespace {
using DeletePackage = void NFS_THISCALL(void*, int);

struct Lifecycle {
    FEngine* engine;
    volatile int stage = -1;
};

void ClearMember(void* list) {
    *static_cast<volatile unsigned*>(list) = NFS_AT(rdata_008A2C14, 4);
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(list));
}

void UnwindMembers(void* payload);

void DestroyMember(void* payload) {
    auto& scope = *static_cast<Lifecycle*>(payload);
    FEngine* const engine = scope.engine;
    const int stage = scope.stage;
    scope.stage = stage - 1;
    switch (stage) {
    case 5:
        ClearMember(&engine->widgetRegistry);
        break;
    case 4:
        ClearMember(&engine->packageCommands);
        break;
    case 3:
        ClearMember(&engine->messages);
        break;
    case 2:
        ClearMember(&engine->libraryPackages);
        break;
    case 1:
        ClearMember(&engine->idlePackages);
        break;
    case 0:
        ClearMember(&engine->activePackages);
        break;
    }
}

void UnwindMembers(void* payload) {
    auto& scope = *static_cast<Lifecycle*>(payload);
    if (scope.stage >= 0) {
        platform::RunWithRuntimeCleanup(DestroyMember, UnwindMembers, payload);
    }
}

void InitializeEngine(void* payload) {
    auto& scope = *static_cast<Lifecycle*>(payload);
    FEngine* const engine = scope.engine;
    auto* const fields = static_cast<volatile FEngine*>(engine);
    fields->field_10 = 0;
    fields->field_c = 0;
    fields->field_8 = 0;
    fields->field_16 = 0;
    fields->field_14 = 0;
    fields->field_20 = 0;
    fields->field_1c = 0;
    fields->field_18 = 0;
    fields->field_24 = 0;
    fields->field_25 = 0;

    fields->activePackages.head = nullptr;
    fields->activePackages.field_c = nullptr;
    fields->activePackages.field_4 = 0;
    fields->activePackages.unk_00 = NFS_AT(rdata_008A2D18, 0x30);
    scope.stage = 0;
    fields->idlePackages.head = nullptr;
    fields->idlePackages.field_c = nullptr;
    fields->idlePackages.field_4 = 0;
    fields->idlePackages.unk_00 = NFS_AT(rdata_008A2D18, 0x30);
    fields->libraryPackages.head = nullptr;
    fields->libraryPackages.tail = nullptr;
    fields->libraryPackages.count = 0;
    fields->libraryPackages.unk_00 = NFS_AT(rdata_008A2D18, 0x30);
    fields->field_10c = 0;
    fields->messages.unk_00 = NFS_AT(rdata_008A2C14, 4);
    fields->messages.head = nullptr;
    fields->messages.tail = nullptr;
    fields->messages.count = 0;
    fields->packageCommands.head = nullptr;
    fields->packageCommands.tail = nullptr;
    fields->packageCommands.count = 0;
    fields->packageCommands.unk_00 = NFS_AT(rdata_008A2D18, 0x30);
    fields->widgetRegistry.head = nullptr;
    fields->widgetRegistry.tail = nullptr;
    fields->widgetRegistry.count = 0;
    fields->widgetRegistry.unk_00 = NFS_AT(rdata_008A2D18, 0x30);
    fields->field_4140 = 0;
    fields->field_0 = 1;
    fields->field_2 = 1;
    fields->field_3 = 1;
    fields->field_524d = 0;
    fields->field_d0 = 0;
    fields->field_4 = nullptr;
    fields->field_2c = 0;
    fields->field_28 = 0;
    fields->field_cc = 0;
    fields->field_1 = 0;
    fields->field_524c = 0;
    fields->field_524e = 0;
    FillWords(engine->unk_80, 0, 0x13);
    fields->field_4144 = 0;
    FillWords(engine->pad_4148, 0, 0x400);
    fields->field_5148 = 0;
    FillWords(engine->pad_514c, 0, 0x40);

    scope.stage = 5;
    RegisterWidgetKinds_5bf940(&engine->widgetRegistry);
    scope.stage = -1;
}

void DestroyEngine(void* payload) {
    auto& scope = *static_cast<Lifecycle*>(payload);
    FEngine* const engine = scope.engine;
    scope.stage = 5;
    engine->Clear();
    scope.stage = 4;
    ClearMember(&engine->widgetRegistry);
    scope.stage = 3;
    ClearMember(&engine->packageCommands);
    scope.stage = 2;
    ClearMember(&engine->messages);
    scope.stage = 1;
    ClearMember(&engine->libraryPackages);
    scope.stage = 0;
    ClearMember(&engine->idlePackages);
    scope.stage = -1;
    ClearMember(&engine->activePackages);
}
}  // namespace

void FEngine::Initialize() {
    Lifecycle scope{this};
    platform::RunWithRuntimeCleanup(InitializeEngine, UnwindMembers, &scope);
}

void FEngine::Clear() {
    auto* const fields = static_cast<volatile FEngine*>(this);
    auto* const list = &fields->activePackages;
    for (FEPackage* node = list->head; node != nullptr; node = list->head) {
        FEPackage* cursor = node;
        while (cursor != nullptr && cursor != node) {
            cursor = static_cast<volatile FEPackage*>(cursor)->next;
        }
        if (cursor != nullptr) {
            auto* const links = static_cast<volatile FEPackage*>(node);
            if (node == list->head) {
                list->head = links->next;
            }
            if (node == list->field_c) {
                list->field_c = links->previous;
            }
            FEPackage* const previous = links->previous;
            if (previous != nullptr) {
                static_cast<volatile FEPackage*>(previous)->next = links->next;
            }
            FEPackage* const next = links->next;
            if (next != nullptr) {
                static_cast<volatile FEPackage*>(next)->previous =
                    links->previous;
            }
            links->next = reinterpret_cast<FEPackage*>(0xabadcafeu);
            links->previous = reinterpret_cast<FEPackage*>(0xabadcafeu);
            list->field_4 = list->field_4 - 1u;
        }
        const unsigned table = static_cast<volatile FEPackage*>(node)->table;
        (*reinterpret_cast<DeletePackage**>(table))(node, 1);
    }
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&idlePackages));
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&libraryPackages));
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&messages));
    ::nfs::memory::runtime::Release(fields->field_4);
    fields->field_4 = nullptr;
    fields->field_d0 = 0;
    fields->field_524d = 0;
    fields->field_2c = 0;
    fields->field_28 = 0;
    fields->field_4144 = 0;
    FillWords(pad_4148, 0, 0x400);
    fields->field_5148 = 0;
    FillWords(pad_514c, 0, 0x40);
    FEOwningList::Clear(reinterpret_cast<FEOwningList*>(&widgetRegistry));
}

void NFS_THISCALL FEngine::Destroy(FEngine* self) {
    Lifecycle scope{self};
    platform::RunWithRuntimeCleanup(DestroyEngine, UnwindMembers, &scope);
}

__attribute__((naked, noipa)) FEngine* NFS_THISCALL
FEngine::DeleteEntry(FEngine*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&Destroy, &memory::runtime::ReleaseUnspecified);
}
}  // namespace nfs::frontend
