#include "game/frontend/garage/state_storage.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "game/text/game_language.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b7d4c.h"
#include "game/frontend/legacy/class_008b7df8.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

void SelectablePartListOption::Destroy() {
    static_cast<volatile SelectablePartListOption*>(this)->base.item.table =
        NFS_AT(rdata_008B7D3C, 0x10);
    // State 0 at 0x7B7A16 owes the base cleanup only while clearing the list.
    platform::RunWithRuntimeCleanup(
        [](void* self) { static_cast<SelectablePartListOption*>(self)->parts.Clear(); },
        [](void* self) { static_cast<SelectablePartListOption*>(self)->base.Destroy(); },
        this);
}

namespace {
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroySelectablePartListOption(SelectablePartListOption* option) {
    option->Destroy();
}

__attribute__((naked, noipa))
SelectablePartListOption* NFS_THISCALL DeleteSelectablePartListOption(
        SelectablePartListOption*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(
        &DestroySelectablePartListOption, &memory::runtime::ReleaseUnspecified);
}
}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b79d0, nfs::frontend::DeleteSelectablePartListOption);
NFS_DIAGNOSTIC_CODE(0x007b79d0, nfs::frontend::DeleteSelectablePartListOption);



// 0x00589300

namespace nfs::sweep51 {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// ---------------------------------------------------------------- the game

// 0x007C66D0 / 0x007C7250 -- the pair the five-byte relays at 0x00652AD0 and
// 0x00652B00 jump to. Every allocation in this band goes through them.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

}  // namespace

void* NFS_THISCALL Construct_7b7940(void* self, void* first, void* second,
                                    void* third);

// 0x007B7940. The word that arrives first is kept at +0x54 and is also the
// first collection key; the other two go on to the base constructor.
void* NFS_THISCALL Construct_7b7940(void* self, void* first, void* second,
                                    void* third) {
    auto* const obj = static_cast<::nfs::frontend::SelectablePartListOption*>(self);
    obj->base.item.Initialize(reinterpret_cast<unsigned>(second), third, nullptr);
    obj->base.selectedRecord = nullptr;
    obj->base.unk_21c = 0u;
    obj->base.item.table = NFS_AT(rdata_008B7D3C, 0x10);
    obj->kind = first;
    obj->parts.Initialize();
    obj->unk_60 = 0u;
    const unsigned kind = reinterpret_cast<unsigned>(obj->kind);
    static_cast<::nfs::frontend::CarCustomizeManager*>(::nfs::OpaqueAt<void>(NFS_AT(carCustomizationStorage)))
        ->CollectSelectableParts(kind, &obj->parts, 0u);
    return self;
}

// 0x007B7A50.
void NFS_THISCALL Insert_7b7a50(void* self, void* first, void* second,
                                void* third) {
    void* const block = Allocate(0x64u);
    void* const built =
        (block != nullptr) ? Construct_7b7940(block, first, second, third)
                           : nullptr;
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x00573960u)(self,
                                                                    built);
}

// 0x007AD640. The thirteen arms are not in source order: the jump table at
// 0x007AD6F4 puts the arm at 0x007AD695 at index 11 and 0x007AD69E at 12.
void NFS_THISCALL Announce_7ad640(void* self) {
    // `this` is the part at +0x6C of Class_008B7DF8: 0x007C2BA0 calls
    // 0x007AD640 at 0x007C2EB7 with ecx at +0x6C of its own `this`.
    auto* const obj = reinterpret_cast<::nfs::frontend::Class_008B7DF8*>(
        static_cast<unsigned char*>(self) - 0x6c);
    static const unsigned kIds[13] = {
        0xce184740u, 0xce1849e1u, 0xce185441u, 0xce187e47u, 0xce183f30u,
        0xce187f32u, 0xce183c96u, 0xce185c2fu, 0xce183937u, 0xce18561eu,
        0xce188180u, 0xce18716eu, 0xce184620u,
    };
    const unsigned index = ::nfs::text::GameLanguage::Current() - 1u;
    obj->field_7c =
        (index <= 0x0cu) ? kIds[index] : 0xce18427du;
    unsigned token = obj->field_7c;
    ::nfs::CodeAt<void(unsigned*, unsigned, void*, void*, unsigned)>(0x00508b10u)(&token, 1u,
                     ::nfs::OpaqueAt<void>(CodeAddress(0x007aa4a0u)), self, 0u);
}

}  // namespace nfs::sweep51

NFS_BIND_CODE(0x007ad640, nfs::sweep51::Announce_7ad640);
NFS_DIAGNOSTIC_CODE(0x007ad640, nfs::sweep51::Announce_7ad640);
NFS_BIND_CODE(0x007b7940, nfs::sweep51::Construct_7b7940);
NFS_DIAGNOSTIC_CODE(0x007b7940, nfs::sweep51::Construct_7b7940);
NFS_BIND_CODE(0x007b7a50, nfs::sweep51::Insert_7b7a50);
NFS_DIAGNOSTIC_CODE(0x007b7a50, nfs::sweep51::Insert_7b7a50);
