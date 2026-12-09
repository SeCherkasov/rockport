#include "game/frontend/widgets/icon_panel_item.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
IconPanelItem* IconPanelItem::InitializePauseOptionIncoming(
        IconPanelItem* item, volatile unsigned* arguments, PauseOption option) {
    // Native captures S12, then S4, then S8 before the accepted base call.
    const unsigned secondary = arguments[2];
    const unsigned name = arguments[0];
    const unsigned payload = arguments[1];
    item->Initialize(name, reinterpret_cast<void*>(payload),
                     reinterpret_cast<void*>(secondary));
    auto* const fields = static_cast<volatile IconPanelItem*>(item);
    if (option == PauseOption::ResumeFreeRoam) {
        // The fourth original argument remains live across base initialization.
        const unsigned char available =
            *reinterpret_cast<const volatile unsigned char*>(arguments + 3);
        fields->unk_22[0] = available == 0 ? 1 : 0;
    }
    switch (option) {
    case PauseOption::ResumeRace:
        fields->table = NFS_AT(rdata_0089B890, 0x9bc); break;
    case PauseOption::SwitchToTuning:
        fields->table = NFS_AT(rdata_0089B890, 0x9c4); break;
    case PauseOption::RestartRace:
        fields->table = NFS_AT(rdata_0089B890, 0x9cc); break;
    case PauseOption::SwitchToOptions:
        fields->table = NFS_AT(rdata_0089B890, 0x9d4); break;
    case PauseOption::ResumeFreeRoam:
        fields->table = NFS_AT(rdata_0089B890, 0x9dc); break;
    case PauseOption::QuitMainMenu:
        fields->table = NFS_AT(rdata_0089B890, 0x9e4); break;
    case PauseOption::QuitQuickRace:
        fields->table = NFS_AT(rdata_0089B890, 0x9ec); break;
    case PauseOption::QuitRaceToFreeRoam:
        fields->table = NFS_AT(rdata_0089B890, 0x9f4); break;
    case PauseOption::QuitRace:
        fields->table = NFS_AT(rdata_0089B890, 0x9fc); break;
    case PauseOption::Inline: __builtin_unreachable();
    }
    fields->unk_45 = 1;
    return item;
}

IconPanelItem* IconPanelItem::InitializePauseOption(
        PauseOption option, unsigned name, void* payload,
        void* secondaryPayload, unsigned char available) {
    volatile unsigned arguments[4] = {name, reinterpret_cast<unsigned>(payload),
        reinterpret_cast<unsigned>(secondaryPayload), available};
    return InitializePauseOptionIncoming(this, arguments, option);
}

// Only these bridges retain native caller homes and TC3/TC4 stack cleanup.
#define PAUSE_OPTION_ENTRY(Name, Extra, Cleanup) \
IconPanelItem* NFS_THISCALL IconPanelItem::InitializePause##Name##Entry( \
        IconPanelItem*, unsigned, void*, void* Extra) { \
    asm volatile( \
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t" \
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
        "and $-16,%%esp\n\tsub $4,%%esp\n\tpush %[option]\n\t" \
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t" \
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\t" \
        "ret $%c[cleanup]\n\t" \
        : : [option] "i"(PauseOption::Name), [cleanup] "i"(Cleanup), \
            [body] "i"(&IconPanelItem::InitializePauseOptionIncoming) : "memory"); \
}
#define PAUSE_EXTRA_WORD , unsigned
PAUSE_OPTION_ENTRY(ResumeRace, , 12)
PAUSE_OPTION_ENTRY(SwitchToTuning, , 12)
PAUSE_OPTION_ENTRY(RestartRace, , 12)
PAUSE_OPTION_ENTRY(SwitchToOptions, , 12)
PAUSE_OPTION_ENTRY(ResumeFreeRoam, PAUSE_EXTRA_WORD, 16)
PAUSE_OPTION_ENTRY(QuitMainMenu, , 12)
PAUSE_OPTION_ENTRY(QuitQuickRace, , 12)
PAUSE_OPTION_ENTRY(QuitRaceToFreeRoam, , 12)
PAUSE_OPTION_ENTRY(QuitRace, , 12)
#undef PAUSE_EXTRA_WORD
#undef PAUSE_OPTION_ENTRY
} // namespace nfs::frontend

NFS_BIND_CODE(0x0051d730, nfs::frontend::IconPanelItem::InitializePauseResumeRaceEntry);
NFS_DIAGNOSTIC_CODE(0x0051d730, nfs::frontend::IconPanelItem::InitializePauseResumeRaceEntry);
NFS_BIND_CODE(0x0051d760, nfs::frontend::IconPanelItem::InitializePauseSwitchToTuningEntry);
NFS_DIAGNOSTIC_CODE(0x0051d760, nfs::frontend::IconPanelItem::InitializePauseSwitchToTuningEntry);
NFS_BIND_CODE(0x0051d790, nfs::frontend::IconPanelItem::InitializePauseRestartRaceEntry);
NFS_DIAGNOSTIC_CODE(0x0051d790, nfs::frontend::IconPanelItem::InitializePauseRestartRaceEntry);
NFS_BIND_CODE(0x0051d810, nfs::frontend::IconPanelItem::InitializePauseSwitchToOptionsEntry);
NFS_DIAGNOSTIC_CODE(0x0051d810, nfs::frontend::IconPanelItem::InitializePauseSwitchToOptionsEntry);
NFS_BIND_CODE(0x0051d840, nfs::frontend::IconPanelItem::InitializePauseResumeFreeRoamEntry);
NFS_DIAGNOSTIC_CODE(0x0051d840, nfs::frontend::IconPanelItem::InitializePauseResumeFreeRoamEntry);
NFS_BIND_CODE(0x0051d880, nfs::frontend::IconPanelItem::InitializePauseQuitMainMenuEntry);
NFS_DIAGNOSTIC_CODE(0x0051d880, nfs::frontend::IconPanelItem::InitializePauseQuitMainMenuEntry);
NFS_BIND_CODE(0x0051d900, nfs::frontend::IconPanelItem::InitializePauseQuitQuickRaceEntry);
NFS_DIAGNOSTIC_CODE(0x0051d900, nfs::frontend::IconPanelItem::InitializePauseQuitQuickRaceEntry);
NFS_BIND_CODE(0x0051d980, nfs::frontend::IconPanelItem::InitializePauseQuitRaceToFreeRoamEntry);
NFS_DIAGNOSTIC_CODE(0x0051d980, nfs::frontend::IconPanelItem::InitializePauseQuitRaceToFreeRoamEntry);
NFS_BIND_CODE(0x0051da00, nfs::frontend::IconPanelItem::InitializePauseQuitRaceEntry);
NFS_DIAGNOSTIC_CODE(0x0051da00, nfs::frontend::IconPanelItem::InitializePauseQuitRaceEntry);
