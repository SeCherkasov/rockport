#include "game/memory/formatting/game_format.h"
#include <cstring>
namespace nfs::memory {
unsigned GameFormatArguments::Word() {
#if defined(__i386__)
    if (legacy) { unsigned value; std::memcpy(&value, legacy, 4); legacy += 4; return value; }
#endif
    return static_cast<unsigned>((values++)->integer);
}
std::uint64_t GameFormatArguments::Integer64() {
#if defined(__i386__)
    if (legacy) { std::uint64_t value; std::memcpy(&value, legacy, 8); legacy += 8; return value; }
#endif
    return (values++)->integer;
}
double GameFormatArguments::Number() {
#if defined(__i386__)
    if (legacy) { double value; std::memcpy(&value, legacy, 8); legacy += 8; return value; }
#endif
    return (values++)->number;
}
const void* GameFormatArguments::Pointer() {
#if defined(__i386__)
    if (legacy) { const void* value; std::memcpy(&value, legacy, 4); legacy += 4; return value; }
#endif
    return (values++)->pointer;
}
} // namespace nfs::memory
