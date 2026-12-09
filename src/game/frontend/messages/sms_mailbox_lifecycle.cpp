#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/arrayscrollermenu.h"
#include "game/frontend/messages/sms_mailbox_detail.h"

#include <bit>
#include "core/fill.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace sms_detail {
void* ResolvePackage(const char* name) {
    if (name == nullptr) return nullptr;
    // Native holds the engine before scanning the name and through fallback.
    void* const engine = Engine();
    if (TextLength(name) == 0) return nullptr;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0)
        return FEPackageManager::Current()->FindPackage(name);
    auto* const root = static_cast<FEngine*>(At<void*>(engine, 0));
    void* found = root->activePackages.FindByName(name);
    if (found == nullptr)
        found = static_cast<FEngine*>(At<void*>(engine, 0))->FindIdlePackage(name);
    return found;
}
void* FindWidget(void* package, unsigned key) {
    return static_cast<FEPackage*>(package)->FindObjectByHash(key);
}
void SelectScript(const char* name, unsigned groupKey, unsigned scriptKey) {
    void* const package = ResolvePackage(name);
    if (package == nullptr) return;
    auto* const group = static_cast<FEObject*>(FindWidget(package, groupKey));
    if (group == nullptr) return;
    void* const script = group->FindScript(reinterpret_cast<const void*>(scriptKey));
    if (script == nullptr) return;
    group->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}
}  // namespace sms_detail
using namespace sms_detail;

struct SmsMailboxScreen::Lifetime {
    SmsMailboxScreen* screen;
    void* setup;
    volatile unsigned* scratch;
    bool credited = false;
};
void SmsMailboxScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::frontend::ArrayScrollerMenu::Destroy(state.screen);
    }
}
void SmsMailboxScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(screen);
    ArrayScrollerMenu::Initialize(screen, state.setup, 1, 6, 1);
    fields->base.table = NFS_AT(rdata_0089EBA0, 0xc);
    fields->messages.table = NFS_AT(rdata_0089EBA0);
    fields->pendingAction = 0;
    fields->careerCategory = 1;
    fields->openRequestedRecord = 0;
    fields->readerVisible = 1;
    fields->refreshPending = 0;
    fields->messages.activateOnPress = 1;
    fields->selectedIds = 0xffff;
    state.credited = true;
    const auto capacity = [fields] {
        return std::bit_cast<int>(static_cast<unsigned>(fields->messages.visibleCount) *
                                  static_cast<unsigned>(fields->messages.columnStride));
    };
    int index = 0;
    if (capacity() > 0) {
        do {
            index = std::bit_cast<int>(static_cast<unsigned>(index) + 1);
            volatile unsigned number = static_cast<unsigned>(index);
            screen->AddRow(number);
        } while (index < capacity());
    }
    screen->Rebuild();
    screen->InitializeSelection(state.setup, *state.scratch);
    screen->AnnounceMailbox();
    state.credited = false;
}
SmsMailboxScreen* SmsMailboxScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, reinterpret_cast<void*>(setupCell), &setupCell};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void SmsMailboxScreen::InitializeSelection(void* setup, volatile unsigned& scratch) {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    SmsRecord* const opened = At<SmsRecord*>(setup, 8);
    PublishSelected(opened);
    SmsRecord* current = opened;
    if (opened != nullptr) {
        fields->openRequestedRecord = 1;
    } else {
        void* const selected = fields->messages.selected;
        current = selected != nullptr ? At<SmsRecord*>(selected, 0x18) : nullptr;
        PublishSelected(current);
        const char* const name = fields->base.packageName;
        if (name != nullptr) {
            void* const engine = Engine();
            const unsigned length = TextLength(name);
            scratch = length;  // Native 553349 reuses the original setup cell.
            if (length != 0) {
                void* package;
                if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
                    package = FEPackageManager::Current()->FindPackage(name);
                } else {
                    auto* const root = static_cast<FEngine*>(At<void*>(Engine(), 0));
                    package = root->activePackages.FindByName(name);
                    if (package == nullptr)
                        package = static_cast<FEngine*>(At<void*>(engine, 0))->FindIdlePackage(name);
                }
                if (package != nullptr) {
                    auto* const group = static_cast<FEObject*>(FindWidget(package, 0x2cf801c2u));
                    if (group != nullptr) {
                        void* const script = group->FindScript(reinterpret_cast<const void*>(0x5079c8f8u));
                        if (script != nullptr) {
                            group->MakeScriptCurrent(script, 0);
                            At<unsigned>(script, 0x10) = 0;
                        }
                    }
                }
                current = SelectedRecord();
            }
        }
    }
    SmsRecord* const record = current;
    if (record != nullptr) {
        fields->careerCategory = record->ShouldDisplay();
        if (SelectedRecord()->ShouldDisplay() != 0)
            fields->selectedCareer = At<unsigned char>(SelectedRecord(), 0);
        else
            fields->selectedOther = At<unsigned char>(SelectedRecord(), 0);
    }
}

void SmsMailboxScreen::Destroy() {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    fields->base.table = NFS_AT(rdata_0089EBA0, 0xc);
    fields->messages.table = NFS_AT(rdata_0089EBA0);
    ::nfs::frontend::ArrayScrollerMenu::Destroy(this);
}
SmsMailboxScreen* SmsMailboxScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct SmsMailboxScreen::Allocation {
    SmsMailboxScreen* block;
    void* const* setup;
    bool credited = true;
    SmsMailboxScreen* result = nullptr;
};
void SmsMailboxScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void SmsMailboxScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.block != nullptr) {
        volatile unsigned setup = PointerBits(*state.setup);
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
SmsMailboxScreen* SmsMailboxScreen::Create(void* const& setup) {
    Allocation state{static_cast<SmsMailboxScreen*>(memory::runtime::Allocate(0xec)), &setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

}  // namespace nfs::frontend
