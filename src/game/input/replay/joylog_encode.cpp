#include "game/input/replay/joylog_buffer.h"
#include <cstdint>

namespace nfs::replay {
unsigned JoylogBuffer::AddEntry(const JoylogEntry& entry, unsigned at) {
    auto* const out = reinterpret_cast<unsigned char*>(
        reinterpret_cast<std::uintptr_t>(data) + (at - static_cast<unsigned>(windowBase)));
    unsigned char header = static_cast<unsigned char>(entry.width);
    header = static_cast<unsigned char>(header << 4);
    header = static_cast<unsigned char>(header + static_cast<unsigned char>(entry.kind));
    *out = header;
    unsigned value = entry.value;
    for (int index = 0; index < entry.width; ++index) {
        out[index + 1] = static_cast<unsigned char>(value);
        value >>= 8;
    }
    return at + static_cast<unsigned>(entry.width) + 1u;
}
}
