#include "game/runtime/process_state.h"

#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::game {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned processQuitRequest __asm__("processQuitRequest");
#endif

bool ProcessState::UsesStartupRaceSettings() {
    return *reinterpret_cast<const int*>(NFS_AT(bss_00926064)) != 0;
}


unsigned& ProcessState::QuitRequestWord() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return processQuitRequest;
#else
    return *reinterpret_cast<unsigned*>(NFS_AT(bss_009257EC));
#endif
}

bool ProcessState::IsQuitRequested() {
    return QuitRequestWord() != 0u;
}

void ProcessState::RequestQuit() {
    QuitRequestWord() = 1u;
}

void ProcessState::RequestQuitOnce() {
    if (QuitRequestWord() == 0u) QuitRequestWord() = 1u;
}

void ProcessState::ClearFrameFlag() {
    auto& flag = *reinterpret_cast<unsigned char*>(NFS_AT(bss_00925855));
    if (flag != 0u) flag = 0u;
}

}  // namespace nfs::game
