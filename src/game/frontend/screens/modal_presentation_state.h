#pragma once

#include <bit>
#include "core/original.h"

namespace nfs::frontend {

struct PendingInGameDialogRequestStorage {
    unsigned char requested;
    unsigned char unk_01[3];
};
static_assert(sizeof(PendingInGameDialogRequestStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned modalPackageDepth __asm__("modalPackageDepth");
extern PendingInGameDialogRequestStorage pendingInGameDialogRequest __asm__("pendingInGameDialogRequest");
extern void* activeInGameDialog __asm__("activeInGameDialog");
#endif

// The stack indexes by these raw bits and several gates compare them as signed.
[[gnu::always_inline]] inline unsigned& ModalPackageDepthStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return modalPackageDepth;
#else
    return *reinterpret_cast<unsigned*>(0x0091cae4u);
#endif
}

[[gnu::always_inline]] inline int ReadModalPackageDepth() {
    return std::bit_cast<int>(ModalPackageDepthStorage());
}

[[gnu::always_inline]] inline int ReadModalPackageDepthVolatile() {
    const volatile unsigned& slot = ModalPackageDepthStorage();
    const unsigned bits = slot;
    return std::bit_cast<int>(bits);
}

[[gnu::always_inline]] inline unsigned char& PendingInGameDialogRequest() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pendingInGameDialogRequest.requested;
#else
    return *reinterpret_cast<unsigned char*>(0x0091ca58u);
#endif
}

[[gnu::always_inline]] inline void*& ActiveInGameDialogSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return activeInGameDialog;
#else
    return *reinterpret_cast<void**>(0x0091ca60u);
#endif
}

}  // namespace nfs::frontend
