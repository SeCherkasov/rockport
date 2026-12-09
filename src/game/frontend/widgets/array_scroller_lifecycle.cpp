#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/widgets/array_scroller.h"

#include "core/original.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* SelectByName(const char*, const void*);
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
}  // namespace nfs::str
namespace nfs::frontend {
struct ArrayScroller::Lifetime {
    ArrayScroller* owner;
    const char* const volatile* name;
    const volatile unsigned* stride;
    const volatile unsigned* count;
    const volatile char* style;
    volatile int stage;
    containers::RingLinks* result = nullptr;
};

void ArrayScroller::ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile ArrayScroller*>(state.owner);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) {
        fields->scriptTable = NFS_AT(rdata_0089B0F4, 0x18);
    } else if (stage == 1) {
        reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->data)->Clear();
    } else {
        reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->rows)->Clear();
    }
}

void ArrayScroller::Unwind(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, Unwind, payload);
    }
}

void ArrayScroller::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const owner = state.owner;
    auto* const fields = static_cast<volatile ArrayScroller*>(owner);
    fields->table = NFS_AT(rdata_0089D204);
    fields->selectionChanged = 0;
    fields->rows.next = &owner->rows;
    fields->rows.previous = &owner->rows;
    state.stage = 0;
    fields->data.next = &owner->data;
    fields->data.previous = &owner->data;
    const char* const name = *state.name;
    state.stage = 1;
    fields->selected = nullptr;
    fields->firstVisible = 0;
    fields->packageName = const_cast<char*>(name);
    owner->scrollbar.Initialize(
        const_cast<char*>(name),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E960)), 1, 1, 0);
    fields->selectionLayout = static_cast<unsigned char>(*state.style);
    fields->scriptTable = NFS_AT(rdata_0089B0F4, 0x18);
    fields->initHash = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(initFieldToken)));
    fields->greyHash = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0BAC, 4)));
    fields->highlightHash = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E0B8)));
    fields->unhighlightHash = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E0C4)));
    const unsigned stride = *state.stride;
    const unsigned count = *state.count;
    state.stage = 2;
    fields->activateOnPress = 0;
    fields->activationMessage = 0x0c407210u;
    fields->columnStride = std::bit_cast<int>(stride);
    fields->visibleCount = std::bit_cast<int>(count);
    fields->languageHash = 0;
    const unsigned key = str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089EE24)));
    fields->region = SelectByName(name, reinterpret_cast<const void*>(key));
    const void* const packageName = fields->packageName;
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    fields->packageNode = ScreenPackageStack::FindPackage(
        static_cast<const ScreenPackageStack*>(registry), static_cast<const char*>(packageName));
    state.stage = -1;
}

void ArrayScroller::Initialize(const char* name, unsigned stride, unsigned count,
                               char style) {
    InitializeBorrowed(&name, &stride, &count, &style);
}

ArrayScroller* ArrayScroller::InitializeBorrowed(
    const char* const volatile* name, const volatile unsigned* stride,
    const volatile unsigned* count, const volatile char* style) {
    Lifetime state{this, name, stride, count, style, -1};
    platform::RunWithRuntimeCleanup(ConstructBody, Unwind, &state);
    return this;
}

void ArrayScroller::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const fields = static_cast<volatile ArrayScroller*>(state.owner);
    fields->table = NFS_AT(rdata_0089D204);
    state.stage = 0;
    fields->scriptTable = NFS_AT(rdata_0089B0F4, 0x18);
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.owner->data)->Clear();
    state.stage = -1;
    state.result = reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(
        &state.owner->rows)->Clear();
}

containers::RingLinks* ArrayScroller::Destroy() {
    Lifetime state{this, nullptr, nullptr, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, Unwind, &state);
    return state.result;
}

__attribute__((noipa)) void ArrayScroller::ClearData() {
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&data)->Clear();
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    fields->selected = nullptr;
    fields->firstVisible = 0;
}

ArrayScroller* NFS_THISCALL ArrayScroller::InitializeStorage(
    ArrayScroller* owner, const char* name, unsigned stride, unsigned count, char style) {
    return owner->InitializeBorrowed(&name, &stride, &count, &style);
}

containers::RingLinks* NFS_THISCALL ArrayScroller::DestroyStorage(ArrayScroller* owner) {
    return owner->Destroy();
}

void NFS_THISCALL ArrayScroller::ClearDataStorage(ArrayScroller* owner) {
    owner->ClearData();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00593090, nfs::frontend::ArrayScroller::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x00593090, nfs::frontend::ArrayScroller::InitializeStorage);
NFS_BIND_CODE(0x0052a600, nfs::frontend::ArrayScroller::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0052a600, nfs::frontend::ArrayScroller::DestroyStorage);
NFS_BIND_CODE(0x00593880, nfs::frontend::ArrayScroller::ClearDataStorage);
NFS_DIAGNOSTIC_CODE(0x00593880, nfs::frontend::ArrayScroller::ClearDataStorage);

namespace nfs::frontend {

struct ArrayDatum;
struct FEScrollyBookEnd;

__attribute__((naked, noipa)) void NFS_THISCALL
OnArrayDatumNotification(ArrayDatum*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("ret $16");
}

__attribute__((naked, noipa)) void NFS_THISCALL
OnScrollyBookEndReaction(FEScrollyBookEnd*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("ret $20");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051d2a0, nfs::frontend::OnArrayDatumNotification);
NFS_DIAGNOSTIC_CODE(0x0051d2a0, nfs::frontend::OnArrayDatumNotification);
NFS_BIND_CODE(0x0058bc50, nfs::frontend::OnScrollyBookEndReaction);
NFS_DIAGNOSTIC_CODE(0x0058bc50, nfs::frontend::OnScrollyBookEndReaction);

NFS_BIND_CODE(0x0052a660,
    nfs::memory::DeleteOwnedStorage<0x0052a660, &nfs::frontend::ArrayScroller::DestroyStorage>);
NFS_DIAGNOSTIC_CODE(0x0052a660,
    nfs::memory::DeleteOwnedStorage<0x0052a660, &nfs::frontend::ArrayScroller::DestroyStorage>);

namespace nfs::frontend {
namespace {

// Preserve the full incoming register reply on these original base-dispatch
// entries. Each derived vtable keeps its own destructor identity.
struct ArrayDatumDispatch { unsigned table; };

template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreArrayDatumDispatch(ArrayDatumDispatch*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_0089B890, 0x99c)),
                   [dispatch] "i"(offsetof(ArrayDatumDispatch, table))
                 : "memory");
}

struct ArraySlotDispatch { unsigned table; };

template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreArraySlotDispatch(ArraySlotDispatch*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_0089B890, 0x9a4)),
                   [dispatch] "i"(offsetof(ArraySlotDispatch, table))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051d290, nfs::frontend::RestoreArrayDatumDispatch<0x0051d290>);
NFS_DIAGNOSTIC_CODE(0x0051d290, nfs::frontend::RestoreArrayDatumDispatch<0x0051d290>);
NFS_BIND_CODE(0x0051d2b0, nfs::memory::DeleteOwnedStorage<0x0051d2b0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051d290>>);
NFS_DIAGNOSTIC_CODE(0x0051d2b0, nfs::memory::DeleteOwnedStorage<0x0051d2b0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051d290>>);
NFS_BIND_CODE(0x0051e280, nfs::frontend::RestoreArrayDatumDispatch<0x0051e280>);
NFS_DIAGNOSTIC_CODE(0x0051e280, nfs::frontend::RestoreArrayDatumDispatch<0x0051e280>);
NFS_BIND_CODE(0x0051e260, nfs::memory::DeleteOwnedStorage<0x0051e260, &nfs::frontend::RestoreArrayDatumDispatch<0x0051e280>>);
NFS_DIAGNOSTIC_CODE(0x0051e260, nfs::memory::DeleteOwnedStorage<0x0051e260, &nfs::frontend::RestoreArrayDatumDispatch<0x0051e280>>);
NFS_BIND_CODE(0x0051e3f0, nfs::frontend::RestoreArrayDatumDispatch<0x0051e3f0>);
NFS_DIAGNOSTIC_CODE(0x0051e3f0, nfs::frontend::RestoreArrayDatumDispatch<0x0051e3f0>);
NFS_BIND_CODE(0x0051e3d0, nfs::memory::DeleteOwnedStorage<0x0051e3d0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051e3f0>>);
NFS_DIAGNOSTIC_CODE(0x0051e3d0, nfs::memory::DeleteOwnedStorage<0x0051e3d0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051e3f0>>);
NFS_BIND_CODE(0x0051e5f0, nfs::frontend::RestoreArrayDatumDispatch<0x0051e5f0>);
NFS_DIAGNOSTIC_CODE(0x0051e5f0, nfs::frontend::RestoreArrayDatumDispatch<0x0051e5f0>);
NFS_BIND_CODE(0x0051e5d0, nfs::memory::DeleteOwnedStorage<0x0051e5d0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051e5f0>>);
NFS_DIAGNOSTIC_CODE(0x0051e5d0, nfs::memory::DeleteOwnedStorage<0x0051e5d0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051e5f0>>);
NFS_BIND_CODE(0x0051ebb0, nfs::frontend::RestoreArrayDatumDispatch<0x0051ebb0>);
NFS_DIAGNOSTIC_CODE(0x0051ebb0, nfs::frontend::RestoreArrayDatumDispatch<0x0051ebb0>);
NFS_BIND_CODE(0x0051eb90, nfs::memory::DeleteOwnedStorage<0x0051eb90, &nfs::frontend::RestoreArrayDatumDispatch<0x0051ebb0>>);
NFS_DIAGNOSTIC_CODE(0x0051eb90, nfs::memory::DeleteOwnedStorage<0x0051eb90, &nfs::frontend::RestoreArrayDatumDispatch<0x0051ebb0>>);
NFS_BIND_CODE(0x0051efb0, nfs::frontend::RestoreArrayDatumDispatch<0x0051efb0>);
NFS_DIAGNOSTIC_CODE(0x0051efb0, nfs::frontend::RestoreArrayDatumDispatch<0x0051efb0>);
NFS_BIND_CODE(0x0051ef90, nfs::memory::DeleteOwnedStorage<0x0051ef90, &nfs::frontend::RestoreArrayDatumDispatch<0x0051efb0>>);
NFS_DIAGNOSTIC_CODE(0x0051ef90, nfs::memory::DeleteOwnedStorage<0x0051ef90, &nfs::frontend::RestoreArrayDatumDispatch<0x0051efb0>>);
NFS_BIND_CODE(0x0051f270, nfs::frontend::RestoreArrayDatumDispatch<0x0051f270>);
NFS_DIAGNOSTIC_CODE(0x0051f270, nfs::frontend::RestoreArrayDatumDispatch<0x0051f270>);
NFS_BIND_CODE(0x0051f280, nfs::memory::DeleteOwnedStorage<0x0051f280, &nfs::frontend::RestoreArrayDatumDispatch<0x0051f270>>);
NFS_DIAGNOSTIC_CODE(0x0051f280, nfs::memory::DeleteOwnedStorage<0x0051f280, &nfs::frontend::RestoreArrayDatumDispatch<0x0051f270>>);
NFS_BIND_CODE(0x0051f300, nfs::frontend::RestoreArrayDatumDispatch<0x0051f300>);
NFS_DIAGNOSTIC_CODE(0x0051f300, nfs::frontend::RestoreArrayDatumDispatch<0x0051f300>);
NFS_BIND_CODE(0x0051f2e0, nfs::memory::DeleteOwnedStorage<0x0051f2e0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051f300>>);
NFS_DIAGNOSTIC_CODE(0x0051f2e0, nfs::memory::DeleteOwnedStorage<0x0051f2e0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051f300>>);
NFS_BIND_CODE(0x0051f4a0, nfs::frontend::RestoreArrayDatumDispatch<0x0051f4a0>);
NFS_DIAGNOSTIC_CODE(0x0051f4a0, nfs::frontend::RestoreArrayDatumDispatch<0x0051f4a0>);
NFS_BIND_CODE(0x0051f480, nfs::memory::DeleteOwnedStorage<0x0051f480, &nfs::frontend::RestoreArrayDatumDispatch<0x0051f4a0>>);
NFS_DIAGNOSTIC_CODE(0x0051f480, nfs::memory::DeleteOwnedStorage<0x0051f480, &nfs::frontend::RestoreArrayDatumDispatch<0x0051f4a0>>);
NFS_BIND_CODE(0x0051fcf0, nfs::frontend::RestoreArrayDatumDispatch<0x0051fcf0>);
NFS_DIAGNOSTIC_CODE(0x0051fcf0, nfs::frontend::RestoreArrayDatumDispatch<0x0051fcf0>);
NFS_BIND_CODE(0x0051fcd0, nfs::memory::DeleteOwnedStorage<0x0051fcd0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051fcf0>>);
NFS_DIAGNOSTIC_CODE(0x0051fcd0, nfs::memory::DeleteOwnedStorage<0x0051fcd0, &nfs::frontend::RestoreArrayDatumDispatch<0x0051fcf0>>);
NFS_BIND_CODE(0x0052a770, nfs::frontend::RestoreArrayDatumDispatch<0x0052a770>);
NFS_DIAGNOSTIC_CODE(0x0052a770, nfs::frontend::RestoreArrayDatumDispatch<0x0052a770>);
NFS_BIND_CODE(0x0052a750, nfs::memory::DeleteOwnedStorage<0x0052a750, &nfs::frontend::RestoreArrayDatumDispatch<0x0052a770>>);
NFS_DIAGNOSTIC_CODE(0x0052a750, nfs::memory::DeleteOwnedStorage<0x0052a750, &nfs::frontend::RestoreArrayDatumDispatch<0x0052a770>>);
NFS_BIND_CODE(0x0058e2a0, nfs::frontend::RestoreArrayDatumDispatch<0x0058e2a0>);
NFS_DIAGNOSTIC_CODE(0x0058e2a0, nfs::frontend::RestoreArrayDatumDispatch<0x0058e2a0>);
NFS_BIND_CODE(0x0058e280, nfs::memory::DeleteOwnedStorage<0x0058e280, &nfs::frontend::RestoreArrayDatumDispatch<0x0058e2a0>>);
NFS_DIAGNOSTIC_CODE(0x0058e280, nfs::memory::DeleteOwnedStorage<0x0058e280, &nfs::frontend::RestoreArrayDatumDispatch<0x0058e2a0>>);
NFS_BIND_CODE(0x007ae670, nfs::frontend::RestoreArrayDatumDispatch<0x007ae670>);
NFS_DIAGNOSTIC_CODE(0x007ae670, nfs::frontend::RestoreArrayDatumDispatch<0x007ae670>);
NFS_BIND_CODE(0x007ae650, nfs::memory::DeleteOwnedStorage<0x007ae650, &nfs::frontend::RestoreArrayDatumDispatch<0x007ae670>>);
NFS_DIAGNOSTIC_CODE(0x007ae650, nfs::memory::DeleteOwnedStorage<0x007ae650, &nfs::frontend::RestoreArrayDatumDispatch<0x007ae670>>);
NFS_BIND_CODE(0x007b34b0, nfs::frontend::RestoreArrayDatumDispatch<0x007b34b0>);
NFS_DIAGNOSTIC_CODE(0x007b34b0, nfs::frontend::RestoreArrayDatumDispatch<0x007b34b0>);
NFS_BIND_CODE(0x007b3490, nfs::memory::DeleteOwnedStorage<0x007b3490, &nfs::frontend::RestoreArrayDatumDispatch<0x007b34b0>>);
NFS_DIAGNOSTIC_CODE(0x007b3490, nfs::memory::DeleteOwnedStorage<0x007b3490, &nfs::frontend::RestoreArrayDatumDispatch<0x007b34b0>>);
NFS_BIND_CODE(0x0051d2d0, nfs::frontend::RestoreArraySlotDispatch<0x0051d2d0>);
NFS_DIAGNOSTIC_CODE(0x0051d2d0, nfs::frontend::RestoreArraySlotDispatch<0x0051d2d0>);
NFS_BIND_CODE(0x0051d2e0, nfs::memory::DeleteOwnedStorage<0x0051d2e0, &nfs::frontend::RestoreArraySlotDispatch<0x0051d2d0>>);
NFS_DIAGNOSTIC_CODE(0x0051d2e0, nfs::memory::DeleteOwnedStorage<0x0051d2e0, &nfs::frontend::RestoreArraySlotDispatch<0x0051d2d0>>);
NFS_BIND_CODE(0x0051e2e0, nfs::frontend::RestoreArraySlotDispatch<0x0051e2e0>);
NFS_DIAGNOSTIC_CODE(0x0051e2e0, nfs::frontend::RestoreArraySlotDispatch<0x0051e2e0>);
NFS_BIND_CODE(0x0051e2c0, nfs::memory::DeleteOwnedStorage<0x0051e2c0, &nfs::frontend::RestoreArraySlotDispatch<0x0051e2e0>>);
NFS_DIAGNOSTIC_CODE(0x0051e2c0, nfs::memory::DeleteOwnedStorage<0x0051e2c0, &nfs::frontend::RestoreArraySlotDispatch<0x0051e2e0>>);
NFS_BIND_CODE(0x0051e470, nfs::frontend::RestoreArraySlotDispatch<0x0051e470>);
NFS_DIAGNOSTIC_CODE(0x0051e470, nfs::frontend::RestoreArraySlotDispatch<0x0051e470>);
NFS_BIND_CODE(0x0051e450, nfs::memory::DeleteOwnedStorage<0x0051e450, &nfs::frontend::RestoreArraySlotDispatch<0x0051e470>>);
NFS_DIAGNOSTIC_CODE(0x0051e450, nfs::memory::DeleteOwnedStorage<0x0051e450, &nfs::frontend::RestoreArraySlotDispatch<0x0051e470>>);
NFS_BIND_CODE(0x0051e650, nfs::frontend::RestoreArraySlotDispatch<0x0051e650>);
NFS_DIAGNOSTIC_CODE(0x0051e650, nfs::frontend::RestoreArraySlotDispatch<0x0051e650>);
NFS_BIND_CODE(0x0051e630, nfs::memory::DeleteOwnedStorage<0x0051e630, &nfs::frontend::RestoreArraySlotDispatch<0x0051e650>>);
NFS_DIAGNOSTIC_CODE(0x0051e630, nfs::memory::DeleteOwnedStorage<0x0051e630, &nfs::frontend::RestoreArraySlotDispatch<0x0051e650>>);
NFS_BIND_CODE(0x0051ec00, nfs::frontend::RestoreArraySlotDispatch<0x0051ec00>);
NFS_DIAGNOSTIC_CODE(0x0051ec00, nfs::frontend::RestoreArraySlotDispatch<0x0051ec00>);
NFS_BIND_CODE(0x0051ec10, nfs::memory::DeleteOwnedStorage<0x0051ec10, &nfs::frontend::RestoreArraySlotDispatch<0x0051ec00>>);
NFS_DIAGNOSTIC_CODE(0x0051ec10, nfs::memory::DeleteOwnedStorage<0x0051ec10, &nfs::frontend::RestoreArraySlotDispatch<0x0051ec00>>);
NFS_BIND_CODE(0x0051ec90, nfs::frontend::RestoreArraySlotDispatch<0x0051ec90>);
NFS_DIAGNOSTIC_CODE(0x0051ec90, nfs::frontend::RestoreArraySlotDispatch<0x0051ec90>);
NFS_BIND_CODE(0x0051ec70, nfs::memory::DeleteOwnedStorage<0x0051ec70, &nfs::frontend::RestoreArraySlotDispatch<0x0051ec90>>);
NFS_DIAGNOSTIC_CODE(0x0051ec70, nfs::memory::DeleteOwnedStorage<0x0051ec70, &nfs::frontend::RestoreArraySlotDispatch<0x0051ec90>>);
NFS_BIND_CODE(0x0051fd50, nfs::frontend::RestoreArraySlotDispatch<0x0051fd50>);
NFS_DIAGNOSTIC_CODE(0x0051fd50, nfs::frontend::RestoreArraySlotDispatch<0x0051fd50>);
NFS_BIND_CODE(0x0051fd30, nfs::memory::DeleteOwnedStorage<0x0051fd30, &nfs::frontend::RestoreArraySlotDispatch<0x0051fd50>>);
NFS_DIAGNOSTIC_CODE(0x0051fd30, nfs::memory::DeleteOwnedStorage<0x0051fd30, &nfs::frontend::RestoreArraySlotDispatch<0x0051fd50>>);
NFS_BIND_CODE(0x0052a740, nfs::frontend::RestoreArraySlotDispatch<0x0052a740>);
NFS_DIAGNOSTIC_CODE(0x0052a740, nfs::frontend::RestoreArraySlotDispatch<0x0052a740>);
NFS_BIND_CODE(0x0052a720, nfs::memory::DeleteOwnedStorage<0x0052a720, &nfs::frontend::RestoreArraySlotDispatch<0x0052a740>>);
NFS_DIAGNOSTIC_CODE(0x0052a720, nfs::memory::DeleteOwnedStorage<0x0052a720, &nfs::frontend::RestoreArraySlotDispatch<0x0052a740>>);
NFS_BIND_CODE(0x00588160, nfs::frontend::RestoreArraySlotDispatch<0x00588160>);
NFS_DIAGNOSTIC_CODE(0x00588160, nfs::frontend::RestoreArraySlotDispatch<0x00588160>);
NFS_BIND_CODE(0x00588140, nfs::memory::DeleteOwnedStorage<0x00588140, &nfs::frontend::RestoreArraySlotDispatch<0x00588160>>);
NFS_DIAGNOSTIC_CODE(0x00588140, nfs::memory::DeleteOwnedStorage<0x00588140, &nfs::frontend::RestoreArraySlotDispatch<0x00588160>>);
NFS_BIND_CODE(0x005881b0, nfs::frontend::RestoreArraySlotDispatch<0x005881b0>);
NFS_DIAGNOSTIC_CODE(0x005881b0, nfs::frontend::RestoreArraySlotDispatch<0x005881b0>);
NFS_BIND_CODE(0x00588190, nfs::memory::DeleteOwnedStorage<0x00588190, &nfs::frontend::RestoreArraySlotDispatch<0x005881b0>>);
NFS_DIAGNOSTIC_CODE(0x00588190, nfs::memory::DeleteOwnedStorage<0x00588190, &nfs::frontend::RestoreArraySlotDispatch<0x005881b0>>);
NFS_BIND_CODE(0x0058e310, nfs::frontend::RestoreArraySlotDispatch<0x0058e310>);
NFS_DIAGNOSTIC_CODE(0x0058e310, nfs::frontend::RestoreArraySlotDispatch<0x0058e310>);
NFS_BIND_CODE(0x0058e2f0, nfs::memory::DeleteOwnedStorage<0x0058e2f0, &nfs::frontend::RestoreArraySlotDispatch<0x0058e310>>);
NFS_DIAGNOSTIC_CODE(0x0058e2f0, nfs::memory::DeleteOwnedStorage<0x0058e2f0, &nfs::frontend::RestoreArraySlotDispatch<0x0058e310>>);
