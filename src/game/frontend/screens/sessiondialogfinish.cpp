#include "game/frontend/screens/main_menu_transition.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/save/storage_interface.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep48 {
void NFS_THISCALL Publish_559e40(void* self, void* record);
}  // namespace nfs::sweep48

// 0x00559E90, 271 bytes, thiscall, bare `ret` -- `this` in ecx (`mov edi,ecx`
// at 0x00559E98) and no stack words. One caller, 0x00560980. It ends on
// `pop edi; mov ecx,esi; pop esi; pop ebx; jmp 0x518DF0` at 0x00559F95, a tail
// call whose `this` is not ours but the registry at 0x0091CB20 -- esi was
// loaded from it at 0x00559F65. 0x00518DF0 has a bare `ret`, so the frame
// passes straight through.
//
// The registry is re-read from 0x0091CB20 four times over the body rather than
// kept, and every test against zero is against ebx, which `xor ebx,ebx` at
// 0x00559E9D sets once and nothing else touches.
//
// The opening arm runs only when both +0x20 and +0x22 of the registry are
// zero, and it rewrites the word at 0x0091CBAC in two steps. First, unless its
// low nibble pair is already 0xB0, the low nibble is forced to 1
// (`and 0xfffffff1; or 0x1`). Then that word's 0xF0 nibble is published to
// 0x0091CBC8 and the 0xA0 bit pair of the word itself is replaced by 0x50
// (`and 0xffffff5f; or 0x50`) -- so 0x0091CBC8 keeps what the nibble was
// before the second step, not after.
//
// Next the name: [[0x91CF90]+0x10] goes through 0x0056DB00, which is the
// identity (`mov eax,ecx; ret`), and the answer is copied into self+0x40 by
// bStrCpy.
//
// Then the fork. All three of the registry's +0x20, +0x22 and +0x24 zero means
// the run finished: +0x25 is raised and 0x00559E40 publishes the registry's
// +0x30 on this screen. Otherwise that +0x30, when it is not null, is freed
// and the slot cleared, and a message box is armed with 0x0A000000 and a key
// chosen without a branch: `neg cl; sbb ecx,ecx` at 0x00559F3F makes -1 when
// +0x24 was non-zero and 0 when it was zero -- `neg` raises the carry exactly
// when its operand was non-zero -- so the mask 0xAEC089E5 is either added to
// 0xF1F3B4BA or not: 0xA0B43E9F with it, 0xF1F3B4BA without. +0x24 is then
// cleared.
//
// The tail is the same six writes and the same forwarded flag update that
// 0x00526860 (nfs::sweep52::Reset_526860) is made of; MSVC inlined it here
// rather than calling it, and it is written out inline for the same reason.
namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00460C70: bStrCpy. cdecl, two stack words. Ours as nfs::str::Copy.
using CopyFn = char*(char* destination, const char* source);

// 0x00559E40: thiscall, `ret 0x4`. Ours as nfs::sweep48::Publish_559e40.
using PublishFn = void NFS_THISCALL(void* self, void* record);

// 0x00652B00: the general heap, cdecl, one stack word. Ours as
// ::nfs::memory::runtime::ReleaseUnspecified.
using ReleaseFn = void* (void* block);



}  // namespace

void NFS_THISCALL UIMemcardBase_HandleAutoSaveError(void* self) {
    void* registry = NFS_OBJ(bss_0091CB20, .field_00);

    if (At<unsigned char>(registry, 0x20) == 0u &&
        At<unsigned char>(registry, 0x22) == 0u) {
        unsigned word = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
        if ((word & 0xf0u) != 0xb0u) {
            word = (word & 0xfffffff1u) | 1u;
        }
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = word & 0xf0u;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = (word & 0xffffff5fu) | 0x50u;
    }

    ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        static_cast<char*>(Field(self, 0x40)),
        attrib::UserProfile::Name(
            At<attrib::UserProfile*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10)));

    registry = NFS_OBJ(bss_0091CB20, .field_00);
    if (At<unsigned char>(registry, 0x20) == 0u &&
        At<unsigned char>(registry, 0x22) == 0u &&
        At<unsigned char>(registry, 0x24) == 0u) {
        At<unsigned char>(registry, 0x25) = 1u;
        ::nfs::Named<PublishFn>(&::nfs::sweep48::Publish_559e40)(
            self, At<void*>(NFS_OBJ(bss_0091CB20, .field_00), 0x30));
    } else {
        if (At<void*>(registry, 0x30) != nullptr) {
            ::nfs::memory::runtime::Release(At<void*>(registry, 0x30));
            At<void*>(registry, 0x30) = nullptr;
            registry = NFS_OBJ(bss_0091CB20, .field_00);
        }

        const unsigned key =
            0xf1f3b4bau +
            (At<unsigned char>(registry, 0x24) != 0u ? 0xaec089e5u : 0u);
        static_cast<MemoryCardDialogScreen*>(self)->ShowConfirmation(key, 0x0a000000u);
        At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x24) = 0u;
    }

    void* const settled = NFS_OBJ(bss_0091CB20, .field_00);
    if (At<unsigned char>(settled, 0x25) == 0u) {
        At<unsigned>(settled, 0x40) = 0u;
    }
    At<unsigned char>(settled, 0x20) = 0u;
    At<unsigned char>(settled, 0x22) = 0u;
    At<unsigned char>(settled, 0x1e) = 0u;
    ::nfs::frontend::FEManager::Current()->controllerPromptsBlocked = 0u;
    At<unsigned char>(settled, 0x1a) = 1u;
    static_cast<::nfs::save::StorageInterface*>(At<void*>(settled, 0xc8))->UpdateFlags(0, -1);

    static_cast<::nfs::frontend::MemoryCard*>(settled)->FinishAutoSaveIcon();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00559e90, nfs::frontend::UIMemcardBase_HandleAutoSaveError);
NFS_DIAGNOSTIC_CODE(0x00559e90, nfs::frontend::UIMemcardBase_HandleAutoSaveError);
