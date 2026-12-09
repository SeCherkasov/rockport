#include "game/audio/streams/stream_callback_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Bodies of EA library unit 19 that have no file of their own yet.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0081C675, 252 bytes. Queues one sound packet on its stream. The
// stream state is at +0x138 of `stream`; its byte +0x25 says the packet
// words are big-endian (swapped byte by byte at 0x0081C69B and
// 0x0081C6EB). The entry built at [ebp-0x30] (0x24 bytes) carries the
// packet size +0x08 in its low 31 bits at +0x04, and at +0x0C one
// pointer per channel (count: byte +0x16 of the stream): the end of the
// packet's offset table (+0x0C) plus the channel's offset. A zero size
// hands the packet back (0x00862B92 with the stream's first word).
// Otherwise the packet is hung before the first channel's data, linked
// to the state's list at +0x0C, the state's byte total at +0x1C grows by
// the size, bit 31 of the entry takes the state's byte +0x24 and the
// entry is appended to the channel at +0x08 (0x0081DEEE), after which
// +0x24 is set. The entry's +0x00 and +0x08 the original never writes;
// they are zero here. cdecl, ret; no caller reads eax.
using ReleaseFn81c675 = void(unsigned owner, void* packet);

void Queue_81c675(void* stream, void* packet) {
    void* const state = At<void*>(stream, 0x138);
    unsigned size = At<unsigned>(packet, 0x8);
    if (At<unsigned char>(state, 0x25) != 0) {
        size = __builtin_bswap32(size);
    }
    alignas(4) unsigned entry[9] = {};
    static_assert(sizeof(entry) == 0x24);
    entry[1] = size & 0x7fffffffu;
    unsigned char* const table = static_cast<unsigned char*>(packet) + 0xc;
    unsigned char* const end =
        table + At<unsigned char>(stream, 0x16) * 4;
    for (int i = 0; i < At<unsigned char>(stream, 0x16); ++i) {
        unsigned offset = At<unsigned>(table, i * 4);
        if (At<unsigned char>(state, 0x25) != 0) {
            offset = __builtin_bswap32(offset);
        }
        entry[3 + i] = reinterpret_cast<unsigned>(end + offset);
    }
    if ((entry[1] & 0x7fffffffu) == 0) {
        ::nfs::CodeAt<ReleaseFn81c675>(0x00862b92u)(
            At<unsigned>(stream, 0x0), packet);
        return;
    }
    At<void*>(reinterpret_cast<void*>(entry[3]), -4) = packet;
    At<unsigned>(packet, 0x0) = At<unsigned>(state, 0xc);
    At<unsigned>(state, 0x1c) += entry[1] & 0x7fffffffu;
    entry[1] = (static_cast<unsigned>(At<unsigned char>(state, 0x24))
                << 31) |
               (entry[1] & 0x7fffffffu);
    ::nfs::audio::StreamCallbackRegistry::Append(At<int>(stream, 0x8), entry);
    At<unsigned char>(state, 0x24) = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081c675, nfs::audio::Queue_81c675);
NFS_DIAGNOSTIC_CODE(0x0081c675, nfs::audio::Queue_81c675);
