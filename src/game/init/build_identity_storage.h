#pragma once

namespace nfs::copy {

// The changelist also forms part of the lobby handshake. The trailing
// pointers retain their native positions and initial targets.
struct BuildIdentityRecord {
    unsigned changelist;
    const void* unk_04[3];
};
static_assert(sizeof(BuildIdentityRecord) == 0x10);

extern BuildIdentityRecord buildIdentityRecord __asm__("buildIdentityRecord");

namespace raw {
extern unsigned char buildIdentityRecord[] __asm__("buildIdentityRecord");
}

namespace at {
inline constexpr unsigned buildIdentityRecord = 0x008f8694u;
}

}  // namespace nfs::copy
