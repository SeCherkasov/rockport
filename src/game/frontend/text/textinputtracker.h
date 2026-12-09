#pragma once

#include <cstddef>
#include <cstdint>

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/text/text_input_tracker.h"

namespace nfs::frontend {

// These counts are destination elements, including the terminating NUL.
// 0x56C9AD..0x56C9CF clears separate 512-byte wide and 256-byte narrow buffers.
constexpr unsigned kTextInputCapacity = 256;
static_assert(sizeof(TextInputTracker::wideText) ==
              kTextInputCapacity * sizeof(uint16_t));

int NFS_THISCALL EncodeTextInput(void* converter, char* out, int capacity,
                                  const unsigned short* source);


template <class Unit>
inline void CopyTextInput(Unit* out, const char* source, unsigned capacity) {
    if (capacity == 0) { return; }
    unsigned written = 0;
    while (written + 1 < capacity && source[written] != 0) {
        // Preserve bStrCpy's sign extension on the no-histogram path.
        out[written] = static_cast<signed char>(source[written]);
        ++written;
    }
    out[written] = 0;
}

}  // namespace nfs::frontend
