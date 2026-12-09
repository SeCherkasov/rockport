#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/base_screen.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/save/memory_card_keyboard_screen.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/manager/manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/main_menu_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// Construct, Create, Destroy, Handle and others, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0054F7D0, 244 bytes. Screen destructor: own vtable 0x0089EAA8, +0x30
// and the word +0xCC of [0x0091CB20] cleared. With bit 0x1000 of
// 0x0091CBAC the callback at 0x0091CBBC (cdecl, if set) gets 0x0091CBC0,
// the block 0x0091CBAC..0x0091CBDC is cleared and 0x0091CBC4 keeps the
// value read before the callback (0x0054F81E, 0x0054F874). The ring at +0x7C
// is emptied node by node, each unlinked and freed (0x00652B00); then the
// base vtable 0x0089B660 and base destructor 0x00572360. Thiscall, `ret`.
using Dtor54f7d0CallbackFn = void(unsigned argument);
using Dtor54f7d0ReleaseFn = void* (void* block);

void NFS_THISCALL Destroy_54f7d0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089EA94, 0x14);
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(NFS_OBJ(bss_0091CB20, .field_00), 0xcc) = 0;
    // Barrier: GCC would test the byte 0x0091CBAD, an address the original
    // never names.
    if ((::nfs::Opaque(Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags))) & 0x1000u) != 0) {
        Dtor54f7d0CallbackFn* const callback =
            Global<Dtor54f7d0CallbackFn*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_10));
        const unsigned kept = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18));
        if (callback != nullptr) {
            callback(Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_14)));
        }
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().package)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().secondWord)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().firstWord)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_10)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_14)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_24)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_28)) = 0;
        Global<unsigned char>(NFS_ADDR(::nfs::frontend::MainMenuTransition::AcceptedProfile())) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_20)) = 0;
        Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18)) = kept;
    }
    void* const ring = static_cast<unsigned char*>(self) + 0x7c;
    void* node = At<void*>(self, 0x7c);
    while (node != ring) {
        void* const next = At<void*>(node, 0x0);
        void* const prev = At<void*>(node, 0x4);
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        ::nfs::memory::runtime::Release(node);
        node = At<void*>(ring, 0x0);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089B660);
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

namespace nfs::sweep18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using OneFn = void NFS_THISCALL(void*, void*);                    // ret 4
using AllocFn = void*(unsigned);

}  // namespace

// ---------------------------------------------------------------------
// Constructors and one-shot initialisers
// ---------------------------------------------------------------------

// 0x0054F8D0. Free-function factory (cdecl, one stack argument): allocate
// 0x88 bytes through the relay's far end, run the base constructor at
// 0x005273D0 (ret 4), clear the tail of the object and close the ring at
// +0x7C on itself. A failed allocation answers null without touching
// anything.
void* Create_54f8d0(void* argument) {
    unsigned char* const self =
        static_cast<unsigned char*>(::nfs::memory::runtime::Allocate(0x88u));
    if (self == nullptr) {
        return nullptr;
    }
    reinterpret_cast<::nfs::frontend::MemoryCardKeyboardScreen*>(self)->Initialize(argument);
    At<unsigned char>(self, 0x68) = 0;
    At<unsigned>(self, 0x6c) = 0;
    At<unsigned>(self, 0x70) = 0;
    At<unsigned char>(self, 0x74) = 0;
    At<unsigned char>(self, 0x75) = 0;
    At<unsigned char>(self, 0x76) = 0;
    At<unsigned>(self, 0x78) = 0;
    At<void*>(self, 0x00) = reinterpret_cast<void*>(NFS_AT(rdata_0089EA94, 0x14));
    At<unsigned>(self, 0x60) = 1;
    unsigned char* const ring = self + 0x7c;
    *reinterpret_cast<unsigned char**>(ring) = ring;
    *reinterpret_cast<unsigned char**>(ring + 4) = ring;
    At<unsigned char>(self, 0x84) = 0;
    return self;
}

}  // namespace nfs::sweep18

namespace nfs::frontend {
void* NFS_THISCALL Construct_54fc90(void* self, void* data) {
    return static_cast<MainMenuScreen*>(self)->Initialize(data);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

using LoadFn_5504d0 = int(const void* name, unsigned first, unsigned second,
                          unsigned third);

}  // namespace

// 0x005504D0, 26 bytes. Marks byte +0x05 and loads package 0x0089B128
// with callback 0x00546480 and this as its context (0x00507DC0, cdecl,
// four words). Thiscall, no stack words, `ret`.
int NFS_THISCALL Load_5504d0(void* self) {
    At<unsigned char>(self, 0x5u) = 1;
    return ::nfs::CodeAt<LoadFn_5504d0>(0x00507dc0u)(
        reinterpret_cast<const void*>(NFS_AT(rdata_0089B128)), CodeAddress(0x00546480u),
        reinterpret_cast<unsigned>(self), 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054f7d0, nfs::frontend::Destroy_54f7d0);
NFS_DIAGNOSTIC_CODE(0x0054f7d0, nfs::frontend::Destroy_54f7d0);
NFS_BIND_CODE(0x00559d40,
            nfs::memory::DeleteOwnedStorage<0x00559d40,
                &nfs::frontend::Destroy_54f7d0>);
NFS_DIAGNOSTIC_CODE(0x00559d40,
            nfs::memory::DeleteOwnedStorage<0x00559d40,
                &nfs::frontend::Destroy_54f7d0>);
NFS_BIND_CODE(0x0054f8d0, nfs::sweep18::Create_54f8d0);
NFS_DIAGNOSTIC_CODE(0x0054f8d0, nfs::sweep18::Create_54f8d0);
NFS_BIND_CODE(0x0054fc90, nfs::frontend::Construct_54fc90);
NFS_DIAGNOSTIC_CODE(0x0054fc90, nfs::frontend::Construct_54fc90);
NFS_BIND_CODE(0x005504d0, nfs::frontend::Load_5504d0);
NFS_DIAGNOSTIC_CODE(0x005504d0, nfs::frontend::Load_5504d0);
