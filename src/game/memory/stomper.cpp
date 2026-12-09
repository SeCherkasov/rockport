#include "game/time/published_clock_ticks.h"
#include "game/memory/stomper.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/world/effects/car_effect_resources.h"
#include "core/original_data/copy.h"
#include "core/original_data/dead/objects.h"
#include "game/render/original_data/objects.h"
#include "game/render/shaders/shader_texture_state.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}

namespace nfs::stl {
unsigned ReturnSecondArgument(unsigned, unsigned second);
}

namespace nfs::memory {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct StompControlStorage {
    unsigned mode;
    unsigned unk_04[2];
};
static_assert(sizeof(StompControlStorage) == 0xc);
extern StompControlStorage stompControlStorage __asm__("stompControlStorage");
#endif

constinit StompEntry carEffectOverrides[5] = {
    {3u, {.storage = &world::CarEffectResources::emitterTransform.words[0]}, 0u},
};

namespace {

NFS_COPY_REF(data_008F9360);
NFS_COPY_REF(bss_0093DA48);
NFS_COPY_REF(bss_009829A0);
NFS_COPY_REF(bss_00925940);
NFS_COPY_REF(bss_009A3AAC);
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_REF(bss_0093D908);
constexpr void* kStompMode = bss_0093D908_ref + 4;
#else
constexpr void* kStompMode = &stompControlStorage.mode;
#endif
NFS_COPY_REF(bss_0093DC00);
NFS_COPY_REF(bss_0093DA4C);

constexpr int kSelectionCandidates[] = {2, 3, 4, 5, 6, 7};
constexpr StompEntry kListEnd{7u, {.storage = nullptr}, 0u};
constinit StompEntry stompEntries[] = {
    {2u, {.storage = data_008F9360_ref}, 0u},
    {2u, {.storage = bss_0093DA48_ref}, 1u},
    kListEnd,
    {4u, {.integerCallback = &stl::ReturnSecondArgument}, 1u},
    kListEnd,
    {2u, {.storage = bss_009829A0_ref + 0x4c}, 0u},
    kListEnd,
    {6u, {.storage = stompEntries + 5}, 0u},
    kListEnd,
    {6u, {.storage = stompEntries + 5}, 0u},
    {6u, {.storage = stompEntries}, 0u},
    kListEnd,
    kListEnd,
    {6u, {.storage = carEffectOverrides}, 0u},
    {6u, {.storage = stompEntries + 3}, 0u},
    {2u, {.storage = bss_00925940_ref + 0xc}, 1u},
    {6u, {.storage = stompEntries + 12}, 0u},
    kListEnd,
    {2u, {.storage = bss_009A3AAC_ref}, 1u},
    kListEnd,
    {2u, {.storage = kStompMode}, 2u},
    {2u, {.storage = bss_0093DC00_ref + 4}, 2u},
    {2u, {.storage = &render::shader_texture_state::storage.texturesWithPredecessor[0]}, 1u},
    {2u, {.storage = bss_0093DA4C_ref + 4}, 0u},
    {2u, {.storage = bss_0093DA4C_ref + 0xc}, 0x80u},
    kListEnd,
    kListEnd,
};
constinit StompEntry* const stompLists[] = {
    nullptr, stompEntries + 13, stompEntries + 9, stompEntries + 7,
    stompEntries + 18, carEffectOverrides, stompEntries + 20,
};
static_assert(sizeof(stompEntries) == 27 * 12);
constinit Stomper* stomperOwner{};

template <class T>
T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

Stomper*& Owner() {
    return stomperOwner;
}

bool IsListIndex(int index) {
    return index > 0 && index < 7;
}

StompEntry* ListAt(int index) {
    return stompLists[index];
}

int SelectionCandidate(unsigned index) {
    return kSelectionCandidates[index];
}

}  // namespace

StompEntry* CarEffectTailList() {
    return stompEntries + 12;
}

StompSnapshot* CaptureEntry(StompEntry* entry, StompSnapshot* cursor) {
    switch (entry->kind) {
    case 0:
        cursor->byte = *static_cast<unsigned char*>(entry->target.storage);
        *static_cast<unsigned char*>(entry->target.storage) = static_cast<unsigned char>(entry->value);
        return cursor + 1;
    case 1:
        cursor->half = *static_cast<unsigned short*>(entry->target.storage);
        *static_cast<unsigned short*>(entry->target.storage) = static_cast<unsigned short>(entry->value);
        return cursor + 1;
    case 2:
    case 3:
        cursor->word = *static_cast<unsigned*>(entry->target.storage);
        *static_cast<unsigned*>(entry->target.storage) = entry->value;
        return cursor + 1;
    case 4:
        cursor->word = entry->target.integerCallback(1, entry->value);
        return cursor + 1;
    case 5:
        // The callback returns ST0; the original snapshot store rounds to float.
        cursor->floating = static_cast<float>(entry->target.floatCallback(1, entry->value));
        return cursor + 1;
    case 6:
        return CaptureList(static_cast<StompEntry*>(entry->target.storage), cursor);
    default:
        return cursor;
    }
}

StompSnapshot* RestoreEntry(StompEntry* entry, StompSnapshot* cursor) {
    switch (entry->kind) {
    case 0:
        *static_cast<unsigned char*>(entry->target.storage) = cursor->byte;
        return cursor + 1;
    case 1:
        *static_cast<unsigned short*>(entry->target.storage) = cursor->half;
        return cursor + 1;
    case 2:
    case 3:
        *static_cast<unsigned*>(entry->target.storage) = cursor->word;
        return cursor + 1;
    case 4:
        entry->target.integerCallback(0, cursor->word);
        return cursor + 1;
    case 5:
        // The saved float travels back as raw bits; discard the callback's ST0.
        entry->target.floatCallback(0, cursor->word);
        return cursor + 1;
    case 6:
        return RestoreList(static_cast<StompEntry*>(entry->target.storage), cursor);
    default:
        return cursor;
    }
}

StompSnapshot* CaptureList(StompEntry* entries, StompSnapshot* cursor) {
    while (entries->kind != 7u) {
        cursor = CaptureEntry(entries, cursor);
        ++entries;  // The next kind is read after the callback.
    }
    return cursor;
}

StompSnapshot* RestoreList(StompEntry* entries, StompSnapshot* cursor) {
    while (entries->kind != 7u) {
        cursor = RestoreEntry(entries, cursor);
        ++entries;
    }
    return cursor;
}

void Stomper::Initialize() {
    enabled = 1;
    buffer = static_cast<StompSnapshot*>(runtime::Allocate(0x400u));
    selected = 0;
}

void Stomper::Switch(int index) {
    Restore();
    Capture(index);
}

void Stomper::Capture(int index) {
    if (IsListIndex(index)) {
        CaptureList(ListAt(index), buffer);
        selected = index;
    }
}

void Stomper::Restore() {
    const int index = selected;
    if (IsListIndex(index)) {
        RestoreList(ListAt(index), buffer);
    }
    selected = 0;
}

void Stomper::Disable() {
    Restore();
    enabled = 0;
}

void Stomper::Reset() {
    const int index = selected;
    if (IsListIndex(index)) {
        RestoreList(ListAt(index), buffer);
    }
    // 65c1b0 clears these in the reverse order to the 65c070 member.
    enabled = 0;
    selected = 0;
}

void Stomper::RestoreKeepingSelection() {
    const int index = selected;
    if (IsListIndex(index)) {
        RestoreList(ListAt(index), buffer);
    }
    selected = index;
}

void Stomper::CaptureKeepingSelection() {
    const int index = selected;
    if (IsListIndex(index)) {
        CaptureList(ListAt(index), buffer);
        selected = index;
    }
}

void InitializeStomper() {
    auto* const owner = static_cast<Stomper*>(runtime::Allocate(sizeof(Stomper)));
    if (owner != nullptr) {
        owner->Initialize();
    }
    Owner() = owner;
}

void ShutdownStomper() {
    Stomper* const owner = Owner();
    if (owner != nullptr) {
        runtime::Release(owner->buffer);
        runtime::Release(owner);
    }
    Owner() = nullptr;
}

void RestoreStomper() {
    if (Stomper* const owner = Owner()) {
        owner->Restore();
    }
}

void EnableStomper() {
    if (Stomper* const owner = Owner()) {
        owner->enabled = 1;
    }
}

void DisableStomper() {
    if (Stomper* const owner = Owner()) {
        owner->Reset();
    }
}

void UpdateStomper() {
    Stomper* const owner = Owner();
    if (owner == nullptr || owner->enabled == 0) {
        return;
    }
    const int due = Global<int>(NFS_AT(bss_00925B04));
    if (due != 0 && due != 0x7fffffff && due > Global<int>(NFS_AT(publishedWallClockTicks))) {
        return;
    }
    if (math::RandomBelow(100u) < 90u) {
        Stomper* const alive = Owner();
        if (alive->selected == 0) {
            return;
        }
        // The timer stores wrap as DWORD additions in the original.
        Global<unsigned>(NFS_AT(bss_00925B04)) =
            Global<unsigned>(NFS_AT(publishedWallClockTicks)) + 0x1f40u;
        alive->Restore();
        return;
    }
    Global<unsigned>(NFS_AT(bss_00925B04)) =
        Global<unsigned>(NFS_AT(publishedWallClockTicks)) + 0xfa0u;
    const unsigned pick = math::RandomBelow(6u);
    const int index = SelectionCandidate(pick);
    Owner()->Switch(index);
}

namespace {
// Adapters preserve the original ECX, stack cleanup and cursor return contracts.
Stomper* NFS_THISCALL ConstructStomper(Stomper* self) {
    self->Initialize();
    return self;
}
void NFS_THISCALL SwitchStomper(Stomper* self, int index) { self->Switch(index); }
void NFS_THISCALL CaptureStomper(Stomper* self, int index) { self->Capture(index); }
void NFS_THISCALL ClearStomper(Stomper* self) { self->Restore(); }
void NFS_THISCALL DisableStomperMember(Stomper* self) { self->Disable(); }
void NFS_THISCALL RestoreSelected(Stomper* self) { self->RestoreKeepingSelection(); }
void NFS_THISCALL CaptureSelected(Stomper* self) { self->CaptureKeepingSelection(); }
void RestoreSelectedGlobal() {
    if (Stomper* const owner = Owner()) { owner->RestoreKeepingSelection(); }
}
void CaptureSelectedGlobal() {
    if (Stomper* const owner = Owner()) { owner->CaptureKeepingSelection(); }
}
StompSnapshot* NFS_THISCALL CaptureEntryAdapter(StompEntry* self, StompSnapshot* cursor) {
    return CaptureEntry(self, cursor);
}
StompSnapshot* NFS_THISCALL RestoreEntryAdapter(StompEntry* self, StompSnapshot* cursor) {
    return RestoreEntry(self, cursor);
}
StompSnapshot* NFS_THISCALL CaptureListAdapter(StompEntry* self, StompSnapshot* cursor) {
    return CaptureList(self, cursor);
}
StompSnapshot* NFS_THISCALL RestoreListAdapter(StompEntry* self, StompSnapshot* cursor) {
    return RestoreList(self, cursor);
}
}  // namespace
}  // namespace nfs::memory

NFS_BIND_CODE(0x0065d970, nfs::memory::InitializeStomper);
NFS_DIAGNOSTIC_CODE(0x0065d970, nfs::memory::InitializeStomper);
NFS_BIND_CODE(0x0065d9b0, nfs::memory::ShutdownStomper);
NFS_DIAGNOSTIC_CODE(0x0065d9b0, nfs::memory::ShutdownStomper);
NFS_BIND_CODE(0x0065c0d0, nfs::memory::ConstructStomper);
NFS_DIAGNOSTIC_CODE(0x0065c0d0, nfs::memory::ConstructStomper);
NFS_BIND_CODE(0x0065c020, nfs::memory::SwitchStomper);
NFS_DIAGNOSTIC_CODE(0x0065c020, nfs::memory::SwitchStomper);
NFS_BIND_CODE(0x00652e10, nfs::memory::CaptureStomper);
NFS_DIAGNOSTIC_CODE(0x00652e10, nfs::memory::CaptureStomper);
NFS_BIND_CODE(0x00652de0, nfs::memory::ClearStomper);
NFS_DIAGNOSTIC_CODE(0x00652de0, nfs::memory::ClearStomper);
NFS_BIND_CODE(0x0065c070, nfs::memory::DisableStomperMember);
NFS_DIAGNOSTIC_CODE(0x0065c070, nfs::memory::DisableStomperMember);
NFS_BIND_CODE(0x0065c1b0, nfs::memory::DisableStomper);
NFS_DIAGNOSTIC_CODE(0x0065c1b0, nfs::memory::DisableStomper);
NFS_BIND_CODE(0x00652eb0, nfs::memory::RestoreStomper);
NFS_DIAGNOSTIC_CODE(0x00652eb0, nfs::memory::RestoreStomper);
NFS_BIND_CODE(0x00652f60, nfs::memory::EnableStomper);
NFS_DIAGNOSTIC_CODE(0x00652f60, nfs::memory::EnableStomper);
NFS_BIND_CODE(0x0065c100, nfs::memory::UpdateStomper);
NFS_DIAGNOSTIC_CODE(0x0065c100, nfs::memory::UpdateStomper);
NFS_BIND_CODE(0x00652e40, nfs::memory::RestoreSelected);
NFS_DIAGNOSTIC_CODE(0x00652e40, nfs::memory::RestoreSelected);
NFS_BIND_CODE(0x00652e70, nfs::memory::CaptureSelected);
NFS_DIAGNOSTIC_CODE(0x00652e70, nfs::memory::CaptureSelected);
NFS_BIND_CODE(0x00652f00, nfs::memory::RestoreSelectedGlobal);
NFS_DIAGNOSTIC_CODE(0x00652f00, nfs::memory::RestoreSelectedGlobal);
NFS_BIND_CODE(0x00652f30, nfs::memory::CaptureSelectedGlobal);
NFS_DIAGNOSTIC_CODE(0x00652f30, nfs::memory::CaptureSelectedGlobal);
NFS_BIND_CODE(0x00652ba0, nfs::memory::CaptureEntryAdapter);
NFS_DIAGNOSTIC_CODE(0x00652ba0, nfs::memory::CaptureEntryAdapter);
NFS_BIND_CODE(0x00652c80, nfs::memory::RestoreEntryAdapter);
NFS_DIAGNOSTIC_CODE(0x00652c80, nfs::memory::RestoreEntryAdapter);
NFS_BIND_CODE(0x00652d40, nfs::memory::CaptureListAdapter);
NFS_DIAGNOSTIC_CODE(0x00652d40, nfs::memory::CaptureListAdapter);
NFS_BIND_CODE(0x00652d70, nfs::memory::RestoreListAdapter);
NFS_DIAGNOSTIC_CODE(0x00652d70, nfs::memory::RestoreListAdapter);
