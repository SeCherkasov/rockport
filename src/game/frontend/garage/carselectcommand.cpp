#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/press_start_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int IndexOfBit_572ff0(unsigned mask);
unsigned BitOfIndex_573020(unsigned index);
}  // namespace nfs::frontend



// 0x007A3F20, 388 bytes, thiscall -- `ret 0x10`, four stack words, `this` in
// ecx (`mov esi,ecx` at 0x007A3F2A). The first word is read at 0x007A3F20
// before any push and is the command key; the third is read at 0x007A3F49 as
// [esp+0x14] with esi and ebx standing, so the frame is return address at
// esp+0x8 and the four words at +0xC, +0x10, +0x14, +0x18. Only the first and
// the third are ever read; the other two are declared so the frame keeps the
// count the `ret 0x10` promises.
//
// Written `void`. Three of the four paths do not return at all: they overwrite
// their own argument slots and `jmp 0x525940` (0x007A402E, 0x007A4073,
// 0x007A409F), and 0x00525940 has `ret 0x10` of its own, so the frame comes
// out the same. The fourth calls 0x00525940 normally at 0x007A3FEA and returns
// without touching eax. Neither shape carries an answer.
//
//   0xEBFCDA65 -- the mode word at self+0x2C and the mask at self+0x30.
//   0xE1FDE1D1 -- open 'Car_Select.fng' carrying that pair.
//   0x911AB364 -- open one of three screens.
//   anything else -- nothing.
//
// In the first arm 0x00572FF0 turns the mask into an index, and when the mode
// is 1 and that index already equals the signed byte at [[0x91CF90]+0xC] the
// body leaves through 0x007A3FD0 having done nothing else. Otherwise the mode
// and the index go to 0x0056DBA0 -- ours as ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort, a bare
// `ret 0x8`, so the two words are pushed and dropped and nothing happens; the
// original makes the call all the same and so do we.
//
// Then self+0x30 takes the whole third argument and is raised to the lowest
// set bit of its low byte: four tests in order, 1, 2, 4 and 8, each rewriting
// the field with the bit it matched. They are not exclusive -- each test reads
// the field back -- so a byte with several bits set ends on the highest of
// them, which is what the chain at 0x007A3F75..0x007A3FB1 spells out.
//
// 0x00516E10 answers the word at 0x0091CAE0, and the original uses that word
// as an address: `mov BYTE PTR [eax+0x1],0x1` at 0x007A3FB6.
//
// In the third arm the flags word [[0x91CF90]+0x12C] picks between two of the
// three screens: bit 2 set together with byte [[0x91CF90]] == 2 and
// [[0x91CF90]+0x18] == 2 gives 'Track_Select.fng', anything else
// 'Track_Options.fng'. Mode 1 short-circuits both and opens 'Car_Select.fng'
// with the bit of the same signed byte.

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

// 0x00572FF0 and 0x00573020: cdecl, one stack word. Ours as
// nfs::frontend::IndexOfBit_572ff0 and nfs::frontend::BitOfIndex_573020.
using IndexOfBitFn = int(unsigned mask);
using BitOfIndexFn = unsigned(unsigned index);

// 0x0056DBA0: stdcall, `ret 0x8`, an empty body. Ours as
// ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort.
using DiscardFn = void NFS_STDCALL(unsigned first, unsigned second);

// 0x00516E10: cdecl, no stack words. Ours as FEManager::Current.
using GlobalWordFn = unsigned();


// 0x00525940: thiscall, `ret 0x10`. Ours as
// nfs::frontend::OpenScreen_525940.
using OpenScreenFn = void NFS_THISCALL(void* self, unsigned char* name,
                                       void* payload, void* extra, char quiet);

unsigned char* Name(unsigned address) {
    return reinterpret_cast<unsigned char*>(address);
}

}  // namespace

void NFS_THISCALL RunCarSelectCommand_7a3f20(void* self, unsigned command,
                                             unsigned /*unused*/,
                                             unsigned mask,
                                             unsigned /*alsoUnused*/) {
    auto* const obj = static_cast<::nfs::frontend::PressStartScreen*>(self);
    if (command == 0xebfcda65u) {
        const int index = ::nfs::Named<IndexOfBitFn>(&::nfs::frontend::IndexOfBit_572ff0)(mask);
        const unsigned mode = At<unsigned>(self, 0x2c);
        void* const hub = NFS_OBJ(bss_0091CF90, .field_00);

        if (mode == 1u &&
            index == static_cast<int>(At<signed char>(hub, 0xc))) {
            return;
        }

        ::nfs::Named<DiscardFn>(&::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort)(mode,
                                              static_cast<unsigned>(index));

        At<unsigned>(self, 0x30) = mask;
        if ((static_cast<unsigned char>(mask) & 1u) != 0u) {
            At<unsigned>(self, 0x30) = 1u;
        }
        if ((At<unsigned char>(self, 0x30) & 2u) != 0u) {
            At<unsigned>(self, 0x30) = 2u;
        }
        if ((At<unsigned char>(self, 0x30) & 4u) != 0u) {
            At<unsigned>(self, 0x30) = 4u;
        }
        if ((At<unsigned char>(self, 0x30) & 8u) != 0u) {
            At<unsigned>(self, 0x30) = 8u;
        }

        auto* const manager = ::nfs::frontend::FEManager::Current();
        manager->allowControllerPromptsDuringSimulation = 1u;

        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x587c018bu,
            static_cast<const char*>(obj->base.packageName), 0);
        return;
    }

    if (command == 0xe1fde1d1u) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
            NFS_OBJ(publishedFrontendController), Name(NFS_AT(rdata_0089D998)),
            At<void*>(self, 0x2c), At<void*>(self, 0x30), 0);
        return;
    }

    if (command != 0x911ab364u) {
        return;
    }

    void* const hub = NFS_OBJ(bss_0091CF90, .field_00);
    if (At<unsigned>(self, 0x2c) == 1u) {
        const unsigned bit = ::nfs::Named<BitOfIndexFn>(&::nfs::frontend::BitOfIndex_573020)(
            static_cast<unsigned>(static_cast<int>(At<signed char>(hub, 0xc))));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
            NFS_OBJ(publishedFrontendController), Name(NFS_AT(rdata_0089D998)), nullptr,
            reinterpret_cast<void*>(bit), 0);
        return;
    }

    if ((At<unsigned char>(hub, 0x12c) & 4u) != 0u &&
        At<unsigned char>(hub, 0x0) == 2u && At<unsigned>(hub, 0x18) == 2u) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
            NFS_OBJ(publishedFrontendController), Name(NFS_AT(rdata_0089FC38)), nullptr, nullptr, 0);
        return;
    }

    ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenScreenFn>(
        NFS_OBJ(publishedFrontendController), Name(NFS_AT(rdata_0089FC24)), nullptr, nullptr, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a3f20, nfs::frontend::RunCarSelectCommand_7a3f20);
NFS_DIAGNOSTIC_CODE(0x007a3f20, nfs::frontend::RunCarSelectCommand_7a3f20);
