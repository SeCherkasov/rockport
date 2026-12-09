#include "game/frontend/flow/content_mode.h"
#include "game/frontend/flow/availability_override.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

constinit unsigned char ContentAvailabilityOverride::byte_ = 0;

namespace {

volatile unsigned& ModeWord() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0092612C));
}

}  // namespace

// 0x0056E2B0 returns the entire mode word without remapping it.
unsigned ContentMode::Current() { return ModeWord(); }

// Easter egg action 2 (0x0065C376) restores the unrestricted catalogue.
void ContentMode::RestoreDefault() { ModeWord() = 0; }

}  // namespace nfs::frontend
