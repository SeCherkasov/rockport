#pragma once

namespace nfs::ai {

struct PursuitDisableGate {
    unsigned disabled;
    unsigned char unk_04[4];
};
static_assert(sizeof(PursuitDisableGate) == 8);
static_assert(alignof(PursuitDisableGate) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PursuitDisableGate pursuitDisableGate __asm__("pursuitDisableGate");
#endif

[[gnu::always_inline]] inline unsigned& PursuitDisabledWord() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return pursuitDisableGate.disabled;
#else
    return *reinterpret_cast<unsigned*>(0x0090d5ecu);
#endif
}

[[gnu::always_inline]] inline unsigned PursuitDisabledWordAddress() {
    return reinterpret_cast<unsigned>(&PursuitDisabledWord());
}

}  // namespace nfs::ai
