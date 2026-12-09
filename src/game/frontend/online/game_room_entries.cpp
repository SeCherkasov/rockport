#include "game/frontend/online/game_room_screen.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::frontend::game_room_entries {
OnlineGameRoomScreen* InitializeBorrowed(OnlineGameRoomScreen* screen, void* volatile* setup) {
    return screen->Initialize(*setup);
}
__attribute__((naked, noipa)) OnlineGameRoomScreen* NFS_THISCALL Initialize(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&InitializeBorrowed) : "memory");
}
void NFS_THISCALL Destroy(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->Destroy(); }
OnlineGameRoomScreen* DeleteBorrowed(OnlineGameRoomScreen* screen, const volatile unsigned* flags) {
    return screen->Delete(*flags);
}
__attribute__((naked, noipa)) OnlineGameRoomScreen* NFS_THISCALL Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4" :: "i"(&DeleteBorrowed) : "memory");
}
__attribute__((naked, noipa)) OnlineGameRoomScreen* Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&OnlineGameRoomScreen::Create) : "memory");
}
void NFS_THISCALL Notify(void* screen, unsigned message, void* second, unsigned third, unsigned fourth) {
    static_cast<OnlineGameRoomScreen*>(screen)->Notify(message, second, third, fourth);
}
void NFS_THISCALL RebuildStatusRows(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RebuildStatusRows(); }
void NFS_THISCALL RebuildReadyRows(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RebuildReadyRows(); }
void NFS_THISCALL PublishSettings(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->PublishSettings(); }
void NFS_THISCALL RefreshReadyState(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RefreshReadyState(); }
void NFS_THISCALL RefreshPingRows(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RefreshPingRows(); }
void SessionBorrowed(volatile unsigned* words) {
    OnlineGameRoomScreen::HandleSessionEvent(words);
}
__attribute__((naked, noipa)) void SessionCallback(int, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&SessionBorrowed) : "memory");
}
void NFS_THISCALL AnnounceRoomName(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->AnnounceRoomName(); }
void NFS_THISCALL RememberParticipantName(void* screen, const char* name) { static_cast<OnlineGameRoomScreen*>(screen)->RememberParticipantName(name); }
void NFS_THISCALL FlushParticipantNames(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->FlushParticipantNames(); }
void NFS_THISCALL ResumeLobby(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->ResumeLobby(); }
void NFS_THISCALL UpdateSelectionLabel(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->UpdateSelectionLabel(); }
void NFS_THISCALL RequestLeave(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RequestLeave(); }
void NFS_THISCALL RebuildMemberRows(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RebuildMemberRows(); }
__attribute__((naked, noipa)) void LeaveCallback(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&OnlineGameRoomScreen::HandleLeaveEvent) : "memory");
}
void NFS_THISCALL StartRace(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->StartRace(); }
void NFS_THISCALL RefreshRaceCountdown(void* screen) { static_cast<OnlineGameRoomScreen*>(screen)->RefreshRaceCountdown(); }
// 513585 reads the original target word after localization may invoke callbacks.
__attribute__((naked, noipa)) unsigned LaunchCallback(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" :: "i"(&OnlineGameRoomScreen::HandleLaunchResult) : "memory");
}
} // namespace nfs::frontend::game_room_entries
#define ROOM_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::game_room_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::game_room_entries::name)
ROOM_ENTRY(0x0055ca20, Initialize);
ROOM_ENTRY(0x005558f0, Destroy);
ROOM_ENTRY(0x0055d340, Delete);
ROOM_ENTRY(0x00561bf0, Create);
ROOM_ENTRY(0x0055d360, Notify);
ROOM_ENTRY(0x00555a90, RebuildStatusRows);
ROOM_ENTRY(0x00555c50, RebuildReadyRows);
ROOM_ENTRY(0x00556150, PublishSettings);
ROOM_ENTRY(0x00522b50, SessionCallback);
ROOM_ENTRY(0x00539920, RefreshReadyState);
ROOM_ENTRY(0x0054ad70, RefreshPingRows);
ROOM_ENTRY(0x00522700, AnnounceRoomName);
ROOM_ENTRY(0x00522760, RememberParticipantName);
ROOM_ENTRY(0x00522870, FlushParticipantNames);
ROOM_ENTRY(0x00537900, ResumeLobby);
ROOM_ENTRY(0x00537970, UpdateSelectionLabel);
ROOM_ENTRY(0x00537c80, RequestLeave);
ROOM_ENTRY(0x00522d90, LeaveCallback);
ROOM_ENTRY(0x00537f60, RebuildMemberRows);
ROOM_ENTRY(0x005229e0, StartRace);
ROOM_ENTRY(0x00539e90, RefreshRaceCountdown);
ROOM_ENTRY(0x00513570, LaunchCallback);
#undef ROOM_ENTRY
