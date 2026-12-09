#include "game/frontend/screens/menuzonetrigger.h"

#include "core/opaque.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char* text); }
namespace nfs::sweep22 {
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}
namespace nfs::frontend {
void* SelectNodeOfKind1_5251a0(const char* screen, const void* key);
namespace {
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
void* Offset(void* object, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
// This head belongs to the inherited child list at +8; padding remains untouched.
void AppendChild(void* head, void* child) {
    void* node = memory::PooledListNodes::Allocate();
    if (node != nullptr) At<Pointer>(node, 8) = child;
    // Preserve the existing native null-allocation splice policy, including its
    // fault path. Do not silently turn it into an allocation-failure return.
    node = Opaque(node);
    void* const last = At<Pointer>(head, 4);
    At<Pointer>(last, 0) = node;
    At<Pointer>(head, 4) = node;
    At<Pointer>(node, 4) = last;
    At<Pointer>(node, 0) = head;
}
}
struct MenuZoneTrigger::Construction {
    MenuZoneTrigger* self;
    const char* screen;
    volatile unsigned* incoming;
    volatile unsigned* stage;
    volatile unsigned* savedSelf;
    bool completed = false;
};
const char* MenuZoneTrigger::PrepareChildList(MenuZoneTrigger* self, const char* screen) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(self);
    void* const head = Offset(self, 8);
    fields->field_0 = NFS_AT(rdata_008A1E80);
    At<Pointer>(head, 0) = head;
    At<Pointer>(head, 4) = head;
    return screen;
}
void MenuZoneTrigger::InitializePresentation(Construction& work) {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    fields->package = const_cast<char*>(work.screen);
    fields->field_18 = 0x00400000u;
    fields->field_1c = 0;
    fields->field_20 = 0;
    fields->field_24 = 0;
    fields->field_28 = 0;
    void* const owner = reinterpret_cast<void*>(work.incoming[0]);
    void* const interface = Offset(this, 0x30);
    // Native state0 is armed before either secondary-base store and registration.
    *work.stage = 0;
    fields->field_30 = NFS_AT(sharedUnitAndBaseInterface, 4);
    fields->field_34 = owner;
    stl::SortedInsert8(owner, CodeAddress(0x005659c0u), interface);
    fields->field_30 = NFS_AT(rdata_008A02A0, 0x19c);
    fields->field_0 = NFS_AT(rdata_008A24F8, 0x2c);
    fields->field_30 = NFS_AT(rdata_008A24F8);
    fields->selectionKey = 0;
    fields->activity = nullptr;
    fields->pulseRequested = 0;
    fields->selectionActive = 0;
    // Native changes only the low state byte at 5A05BD.
    *reinterpret_cast<volatile unsigned char*>(work.stage) = 1;
    fields->selectionStamp = 0;
}
void MenuZoneTrigger::ResolvePresentationResources() {
    auto* const fields = static_cast<volatile MenuZoneTrigger*>(this);
    const unsigned groupKey = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A24E8)));
    fields->field_38 = sweep22::ExpandRecord_58bbd0(this, groupKey);
    const unsigned iconKey = str::HashUpperUnsigned(Text(NFS_AT(rdata_008A24DC)));
    const char* const screen = static_cast<const char*>(fields->package);
    void* const child = SelectNodeOfKind1_5251a0(screen, reinterpret_cast<const void*>(iconKey));
    if (child != nullptr) AppendChild(Offset(this, 8), child);
    fields->icon = child;
    fields->alternateIcon = sweep22::ExpandRecord_58bbd0(this, 0xda8141d4u);
}
void MenuZoneTrigger::ConstructPresentation(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    work.self->InitializePresentation(work);
    work.self->ResolvePresentationResources();
    work.completed = true;
}
void MenuZoneTrigger::ReleaseConstructionStage(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    const unsigned stage = *work.stage;
    *work.stage = stage - 1;
    // Own native actions873420/873428 read the saved self after decrementing
    // the credit. A callback may have changed this actual S-10 cell.
    void* const self = reinterpret_cast<void*>(*work.savedSelf);
    if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x005659d0u)(Offset(self, 0x30));
    else CodeAt<void NFS_THISCALL(void*)>(0x0059c930u)(self);
}
void MenuZoneTrigger::UnwindConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    // The runtime boundary also calls cleanup on normal return. Keep the
    // completed object and its borrowed native state word intact in that case.
    if (work.completed) return;
    while (*work.stage != 0xffffffffu) {
        platform::RunWithRuntimeCleanup(ReleaseConstructionStage, UnwindConstruction, payload);
    }
}
MenuZoneTrigger* MenuZoneTrigger::InitializeBorrowed(const char* screen,
    volatile unsigned* incoming, volatile unsigned* stage, volatile unsigned* savedSelf) {
    Construction work{this, screen, incoming, stage, savedSelf};
    platform::RunWithRuntimeCleanup(ConstructPresentation, UnwindConstruction, &work);
    // Normal completion leaves the borrowed native S-4 state word untouched;
    // the private completion flag disarms construction rollback instead.
    return this;
}
}  // namespace nfs::frontend
