#include "game/frontend/race/pursuit_data.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/pause_menu_screen.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Accepted nearest providers; neither algorithm belongs to this callback.
bool VersionMatches_56dc00();
void* PostLocalisedRecord_598c00(void*, void*, void*, void*, void*, void*,
    void*, void*, void*, unsigned, ...);
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
}

unsigned PauseMenuScreen::QuitConfirmationText(void* initialRace) {
    const unsigned mode = Read(reinterpret_cast<unsigned>(initialRace) + 0x1964u);
    if (mode == 1) {
        const unsigned profile = Read(NFS_AT(bss_0091CF90));
        // Native holds this word before reading the flag word.
        const unsigned state = Read(profile + 0x13cu);
        const bool second = (Read(profile + 0x12cu) & 0x40u) != 0;
        if (state == 0)
            return 0xc0d1faf6u + (second ? 0x2e6ea4bau : 0u);
        return 0x73dbc497u + (second ? 0x006326bau : 0u);
    }
    if (mode == 0) return 0x1db1cde5u;
    const unsigned profile = Read(NFS_AT(bss_0091CF90));
    const unsigned data = Read(profile + 0x10u);
    if (ReadByte(data + 0xb0u) > 0x0fu || VersionMatches_56dc00())
        return 0xecd92696u;
    // The readiness callback may replace the current race/profile globals.
    const unsigned race = Read(::nfs::race::PublishedRaceStatus::Address());
    if (Read(race + 0x1960u) == 1) return 0xcde4cae8u;
    return 0x6925d0beu + (static_cast<const volatile PursuitData&>(CurrentPursuitData()).inPursuit != 0 ? 0xac7be4ebu : 0u);
}

void PauseMenuScreen::ConfirmQuitToFrontEndIncoming(volatile unsigned* arguments) {
    if (arguments[1] != 0x0c407210u) return;
    void* const initialRace = Pointer(Read(::nfs::race::PublishedRaceStatus::Address()));
    *reinterpret_cast<volatile Word*>(NFS_AT(bss_0091CA2C)) = 0xe5c9c609u;
    const unsigned caption = QuitConfirmationText(initialRace);
    // The original S4 is captured only after all caption callbacks and reads.
    void* const target = Pointer(arguments[0]);
    PostLocalisedRecord_598c00(target, Pointer(NFS_AT(rdata_0089736C)), Pointer(1),
        Pointer(0x417b2601u), Pointer(0x1a294dadu), Pointer(0x43da9fd0u),
        Pointer(0xb4623f67u), Pointer(0xb4623f67u), Pointer(1), caption);
}

void PauseMenuScreen::ConfirmQuitToFrontEnd(void* target, unsigned key) {
    volatile unsigned arguments[2] = {reinterpret_cast<unsigned>(target), key};
    ConfirmQuitToFrontEndIncoming(arguments);
}

void NFS_STDCALL PauseMenuScreen::ConfirmQuitToFrontEndEntry(
        void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $20\n\t"
        : : [body] "i"(&PauseMenuScreen::ConfirmQuitToFrontEndIncoming) : "memory");
}
}
NFS_BIND_CODE(0x0051da30, nfs::frontend::PauseMenuScreen::ConfirmQuitToFrontEndEntry);
NFS_DIAGNOSTIC_CODE(0x0051da30, nfs::frontend::PauseMenuScreen::ConfirmQuitToFrontEndEntry);
