#include "game/audio/codecs/three_bit_adpcm_quantizer.h"
#include "game/string/formatting/formatter.h"
#include "game/memory/allocation/network_heap.h"
#include "platform/audio.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"



// The sound engine library around 0x00864960 (CreateEngine) and 0x00866260
// (the device property setter), both in msvc/writewidestring.cpp.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007C6100 -- sprintf, cdecl, variadic.

// 0x00866DB0, 70 bytes. Formats an IPv4 address word (low byte first) and
// a port in network order (its two low bytes swapped) as "%d.%d.%d.%d:%d"
// (0x008C8470) into the static buffer 0x009C506C, which it answers.
// Cdecl, bare `ret`.
char* FormatAddress_866db0(unsigned address, unsigned port) {
    static char buffer[32];
    static constexpr char format[] = "%d.%d.%d.%d:%d";
    const unsigned host = ((port & 0xffu) << 8) | ((port >> 8) & 0xffu);
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        buffer, format,
        address & 0xffu, (address >> 8) & 0xffu, (address >> 16) & 0xffu,
        address >> 24, host);
    return buffer;
}

// 0x0078AF30 -- the counted heap allocator, cdecl, one word.

// 0x00866490, 46 bytes, slot 0 of 0x008C8440 (the factory SelectDecoder
// calls). Builds the level table (0x00866430), allocates 12 bytes
// (0x0078AF30) and, when that succeeded, zeroes them, stores the table
// 0x008C8440 at +0x0 and `parameter` at +0x4; answers the block. Cdecl,
// bare `ret`.
void* Create_866490(int parameter) {
    ThreeBitAdpcmQuantizer::BuildStepTable();
    void* const made = ::nfs::memory::AllocateNetworkBlock(0xc);
    if (made == nullptr) {
        return nullptr;
    }
    At<unsigned>(made, 0x0) = 0;
    At<int>(made, 0x4) = 0;
    At<unsigned>(made, 0x8) = 0;
    At<unsigned>(made, 0x0) = NFS_AT(rdata_008C8440);
    At<int>(made, 0x4) = parameter;
    return made;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00866db0, nfs::audio::FormatAddress_866db0);
NFS_DIAGNOSTIC_CODE(0x00866db0, nfs::audio::FormatAddress_866db0);
NFS_BIND_CODE(0x00866490, nfs::audio::Create_866490);
NFS_DIAGNOSTIC_CODE(0x00866490, nfs::audio::Create_866490);
