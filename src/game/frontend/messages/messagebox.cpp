#include "game/input/replay/session.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
const unsigned short* ScanMany_519390(const unsigned short* text, unsigned count, const unsigned short* const* list);
void NFS_THISCALL UIMemcardBase_HandleAutoSaveError(void* self);
void* NFS_THISCALL CopyTable_517f80(void* self, const void* title, unsigned count, const void* const* entries);
}  // namespace nfs::frontend
namespace nfs::input {
void SyncWideString_660400(unsigned short* text, unsigned tag);
}  // namespace nfs::input



// 0x00560980, 577 bytes, slot 0 of vtable_0089CD78. thiscall, `ret 0xC` --
// three stack words, and `this` is never read: the one caller (0x00560DC0) does
// set ecx to 0x008F399C at 0x00560E2E, so the convention is thiscall and the
// object is unused. eax is not read either -- 0x00560E38 is a `push esi`.
//
// The three words are the title of a message box, a default count and the
// array of its lines. The count is asked of 0x00660270, which answers the
// default when the flag at 0x009258D4 is clear and a localised count when it is
// not; the title and every line are passed through 0x00660400 first, which is
// the same localisation applied in place.
//
// The SEH frame of the prologue exists for the two 0xC04-byte allocations
// below: the block goes into the slot at [esp+0x20] -- which is the first
// argument's own slot, free because ebx holds it -- and the try level into
// [esp+0x18]. Neither is game state, we build without exceptions, and the frame
// is not reproduced.
//
// The manager at 0x0091CB20 is told it is busy (+0x14) and then answers which
// of three things happens, and the three do not overlap:
//
//   * +0x1E set and the mode at 0x0091CBAC not 0xB0 -- the box is built and
//     hung on +0x30 of the manager, and then either 0x00559E90 runs (mode 0xB0,
//     or a screen already at +0xCC) or 0x00527940 is asked for 0x91. An empty
//     list ends it before any of that, and the busy byte is put back;
//   * otherwise, with a screen at +0xCC whose byte at +0x76 is clear, the three
//     first lines go straight to 0x0054FB00. They are read whether or not the
//     count reaches three, which is the original's own path;
//   * otherwise the box is built the same way, but the one already hanging on
//     +0x30 is freed first.
//
// A state at +0x40 of 8 or 9 with an empty list ends the second and third
// before they start.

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

// 0x0064C9A0: `mov eax,ds:0x9258D8; ret`. cdecl, nothing on the stack.

// 0x00660200: cdecl, three words, bare `ret`. Not ours.
using NoticeFn = void(int first, int second, int tag);

// 0x00660400: localise one wide string in place. cdecl, two words. Replaced by
// nfs::input::SyncWideString_660400, hence CodeAt.
using SyncFn = void(unsigned short* text, unsigned tag);

// 0x00660270: the count, localised or as given. cdecl, three words, bare
// `ret`. Not ours.
using CountFn = unsigned(unsigned given, unsigned width, unsigned tag);

// 0x00519390: scan the title against the list. cdecl, three words, bare `ret`.
// Replaced by nfs::frontend::ScanMany_519390, hence CodeAt.
using ScanFn = const unsigned short*(const unsigned short* text, unsigned count,
                                     const unsigned short* const* list);

// 0x00652AD0 and 0x00652B00: the allocator and the free. cdecl, one word each.
// Replaced by ::nfs::memory::runtime::Allocate and ::nfs::memory::runtime::ReleaseUnspecified, hence
// CodeAt.
using FreeFn = void* (void* block);

// 0x00517F80: fill the box from the title and the list. thiscall, `ret 0xC`.
// Replaced by nfs::frontend::CopyTable_517f80, hence CodeAt.
using CopyFn = void* NFS_THISCALL(void* self, const void* title, unsigned count,
                                  const void* const* entries);


// 0x00559E90: thiscall, nothing on the stack. Not ours. The object arrives
// in ecx -- `mov edi,ecx` is its second instruction -- and the caller puts the
// screen at manager+0xCC there: 0x00560A8A is `mov ecx,[edx+0xcc]`, and the
// two branches into this call (0x00560A9F, 0x00560AA3) both come from tests on
// that same register. Guard and object are one value, exactly as at 0x005F81D0.
using StepFn = void NFS_THISCALL(void* screen);

// 0x0054FB00: `ret 0x14` -- thiscall, five words plus the object in ecx
// (`mov esi,ecx` is its fourth instruction). The caller loads it the same way:
// 0x00560AFC is `mov ecx,[eax+0xcc]`, tested at 0x00560B02 and read at
// 0x00560B0A before the branch that reaches the call.

}  // namespace

void NFS_THISCALL PostMessageBox_560980(void* self, unsigned short* title,
                                        unsigned given,
                                        const unsigned short* const* entries) {
    (void)self;

    if (::nfs::replay::CaptureStateWord() != 0) {
        ::nfs::CodeAt<NoticeFn>(0x00660200u)(1, 8, 9);
    }
    ::nfs::Named<SyncFn>(&::nfs::input::SyncWideString_660400)(title, 9);

    const unsigned count =
        ::nfs::CodeAt<CountFn>(0x00660270u)(given, 0x20u, 9u);
    for (unsigned line = 0; line < count; ++line) {
        ::nfs::Named<SyncFn>(&::nfs::input::SyncWideString_660400)(
            const_cast<unsigned short*>(entries[line]), 9);
    }
    ::nfs::Named<ScanFn>(&::nfs::frontend::ScanMany_519390)(title, count, entries);

    At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x14) = 1u;
    void* const manager = NFS_OBJ(bss_0091CB20, .field_00);

    if (At<unsigned char>(manager, 0x1e) != 0 &&
        (Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u) != 0xb0u) {
        if (count == 0u) {
            At<unsigned char>(manager, 0x14) = 0u;
            return;
        }

        void* const block = ::nfs::memory::runtime::Allocate(0xc04u);
        void* built = nullptr;
        if (block != nullptr) {
            built = ::nfs::Named<CopyFn>(&::nfs::frontend::CopyTable_517f80)(
                block, title, count,
                reinterpret_cast<const void* const*>(entries));
        }
        At<void*>(NFS_OBJ(bss_0091CB20, .field_00), 0x30) = built;

        const unsigned mode = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u;
        void* const current = At<void*>(NFS_OBJ(bss_0091CB20, .field_00), 0xcc);
        if (mode != 0xb0u && current == nullptr) {
            ::nfs::frontend::MainMenuTransition::RequestWords(0, 0, 0x91, 0, 0, 0, 0);
            return;
        }
        ::nfs::Named<StepFn>(&::nfs::frontend::UIMemcardBase_HandleAutoSaveError)(current);
        return;
    }

    const int state = At<int>(manager, 0x40);
    if (state >= 8 && state <= 9 && count == 0u) {
        return;
    }

    void* const screen = At<void*>(manager, 0xcc);
    if (screen == nullptr) {
        return;
    }

    if (At<unsigned char>(screen, 0x76) == 0) {
        // The three lines are read whether or not the count reaches three.
        static_cast<::nfs::frontend::MemoryCardDialogScreen*>(screen)->ApplyDialogMode(
            title, count, const_cast<unsigned short*>(entries[0]),
            const_cast<unsigned short*>(entries[1]),
            const_cast<unsigned short*>(entries[2]));
        return;
    }

    void* const previous = At<void*>(manager, 0x30);
    if (previous != nullptr) {
        ::nfs::memory::runtime::Release(previous);
        At<void*>(manager, 0x30) = nullptr;
    }

    void* const block = ::nfs::memory::runtime::Allocate(0xc04u);
    if (block == nullptr) {
        At<void*>(NFS_OBJ(bss_0091CB20, .field_00), 0x30) = nullptr;
        return;
    }
    At<void*>(NFS_OBJ(bss_0091CB20, .field_00), 0x30) =
        ::nfs::Named<CopyFn>(&::nfs::frontend::CopyTable_517f80)(
            block, title, count, reinterpret_cast<const void* const*>(entries));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00560980, nfs::frontend::PostMessageBox_560980);
NFS_DIAGNOSTIC_CODE(0x00560980, nfs::frontend::PostMessageBox_560980);
