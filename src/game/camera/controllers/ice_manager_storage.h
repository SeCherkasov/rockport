#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

// The camera owns the persistent ICE image. The comparison declaration
// supplies the byte layout; ICEManager exposes the live camera interface.
using ICEManagerStorage = Data_008EE320;
extern ICEManagerStorage iceManagerStorage __asm__("iceManagerStorage");

namespace raw {
extern unsigned char iceManagerStorage[] __asm__("iceManagerStorage");
}

namespace at {
inline constexpr unsigned iceManagerStorage = 0x008EE320u;
}

}  // namespace nfs::copy
