#include "game/frontend/online/online_mode_menu_screen.h"
#include "game/frontend/customization/customization_mode_screen.h"
#include "game/frontend/career/career_session_screen.h"
#include "game/frontend/career/career_main_screen.h"
#include "game/frontend/screens/settings_main_screen.h"
#include "game/frontend/screens/trailers_options_screen.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x00570660, 511 bytes, cdecl -- one stack word, bare `ret`, the answer in
// eax. It stands in zFe2.obj and it is a factory: it reads the flag word the
// game keeps at +0x12C of the object behind 0x0091CF90 and builds one of six
// objects, handing each one the single argument it was given.
//
// The six branches are read off the bit the original shifts into place, and
// nothing else separates them:
//
//   bit 4 (`shr edx,4`)  the object behind +0x10 is asked for its word at
//                        +0x24; seven takes 0x00545E30 over 0x148 bytes, and
//                        anything else takes 0x00545250 over 0x14C -- the same
//                        pair the default branch ends with;
//   bit 0                0x00549280 over 0x148;
//   bit 8                0x00549300 over 0x148;
//   bit 10               0x007BA4A0 over 0x148;
//   bit 2                0x007BA3F0 over 0x148;
//   nothing of the above 0x00545250 over 0x14C.
//
// The order is the original's: the bits are asked one after another and the
// first that answers wins, so a word carrying two of them takes the earlier.
// The flag word is read once, into eax, and every later branch shifts that
// same copy -- except the test of bit 0 at 0x0057070B, which goes back to
// memory (`test BYTE PTR [ecx+0x12c],0x1`). Written out that is the same
// value: nothing between the two reads writes it.
//
// Each branch delegates allocation and constructor credits to its typed owner.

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

constexpr auto kGame = NFS_DATA_LOCATION(bss_0091CF90);

}  // namespace

__attribute__((noipa)) void* MakeByFlagsIncoming(const volatile unsigned* setup) {
    void* const argument = reinterpret_cast<void*>(*setup);
    void* const game = Global<void*>(NFS_LOCATION_ADDRESS(kGame));
    const unsigned flags = At<unsigned>(game, 0x12c);

    if (((flags >> 4) & 1u) != 0u) {
        if (At<unsigned>(At<void*>(game, 0x10), 0x24) == 7u) {
            return TrailersOptionsScreen::Create(argument);
        }
        return SettingsMainScreen::Create(argument);
    }
    if ((At<unsigned>(game, 0x12c) & 1u) != 0u) {
        return CareerMainScreen::Create(argument);
    }
    if (((flags >> 8) & 1u) != 0u) {
        return CareerSessionScreen::Create(argument);
    }
    if (((flags >> 0xa) & 1u) != 0u) {
        return OnlineModeMenuScreen::Create(*setup);
    }
    if (((flags >> 2) & 1u) != 0u) {
        return CustomizationModeScreen::Create(*setup);
    }
    return SettingsMainScreen::Create(argument);
}

// Borrow the factory's original setup cell for the customization allocation path.
__attribute__((naked, noipa)) void* MakeByFlags_570660(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&MakeByFlagsIncoming) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00570660, nfs::frontend::MakeByFlags_570660);
NFS_DIAGNOSTIC_CODE(0x00570660, nfs::frontend::MakeByFlags_570660);
