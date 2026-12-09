#include "game/world/original_data/world_object_slots.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/audio/state/audio_pool_storage.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/streams/world_streaming_state.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::time {
}  // namespace nfs::time



// 0x004BAEC0 -- one service pass over a stream's ring buffer: retire the
// records the reader has already walked past, compact the ring when the tail
// has no room left, and either hand the decoder its next chunk out of memory
// or post a read request for it.
//
// cdecl, bare `ret`. Two stack arguments: the stream object at [esp+4] (taken
// into esi at 0x004BAEC3, before `push edi`) and a count at [esp+8] (taken
// into ebx at 0x004BB061, after it).
//
// The object is a streaming ring plus a record list. Only the fields this pass
// touches are named, and each name is what the body proves about it:
//
//     +0x004  the lock. 0x007EC1BD/0x007EC1C8 are two-instruction thunks that
//             add four to ecx and hand the result to the imported
//             EnterCriticalSection/LeaveCriticalSection, so the section itself
//             sits at +0x08 and +0x04 is what the caller names.
//     +0x030  a block, handed to 0x004B1DD0 which answers whether it lies in
//             the audio pool at 0x00912840.
//     +0x038  the ring base, +0x03C the wrap origin, +0x040 the ring end.
//     +0x044  the state word; 2 is what every bail-out here writes.
//     +0x04C  the count the second argument is measured against.
//     +0x054  a flag that switches that whole test off.
//     +0x05C  the read cursor, +0x060 and +0x064 the live block's ends.
//     +0x068 head, +0x070 tail, +0x06C current and +0x074 free list of the
//             record list; a record carries +0x04 state, +0x08 prev,
//             +0x0C next, +0x10 kind, +0x118 cursor, +0x11C limit and
//             +0x124 the ring position one past its data.
//     +0x17C the source handle, +0x180 its origin, +0x184 the request,
//     +0x188 the chunk this pass settled on and +0x18C the smallest chunk
//             worth asking for.
//
// Two words in the ring are markers rather than data: -1 says "wrap to the
// origin" and -2 says "skip the count at +4". The opening loop steps the
// cursor over both, and the compaction at 0x004BAFED leaves a -1 marker of
// length 8 behind at the old block start.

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

// 0x007EC1BD / 0x007EC1C8 -- ecx and nothing else, bare `ret`.
using LockFn = void NFS_THISCALL(void* owner);
// 0x004B1DD0 -- cdecl, one argument, bare `ret`; answers in al.
// 0x00462430 -- cdecl, one argument, bare `ret`. Its answer is what `fmul` at
// 0x00462493 left in st(0), so it is eighty bits wide and declared as such
// even though this caller drops it with `fstp st(0)`.
using ElapsedFn = long double(int stamp);
// 0x0045CE40 Timer_Read -- cdecl, no arguments, bare `ret`.
using StampFn = int();
// 0x004BADF0 -- cdecl, three arguments, bare `ret`.
using FeedFn = void(int first, int second, void* self);
// 0x007EDB85 -- cdecl, six arguments ([ebp+0x8]..[ebp+0x1C]), bare `ret`.
using PostReadFn = void*(void* handle, int origin, void* into, int bytes,
                         int count, void* self);
// 0x007EDABB -- cdecl, two arguments, bare `ret`.
using QueueFn = void(void* request, void* completion);

}  // namespace

void restartstream(void* self, int wanted) {
    // 0x004BAEC7 -- step the cursor over the markers ahead of it.
    while (At<unsigned>(self, 0x5c) != At<unsigned>(self, 0x60)) {
        const unsigned at = At<unsigned>(self, 0x5c);
        const int word = *reinterpret_cast<const int*>(at);
        if (word == -1) {
            At<unsigned>(self, 0x5c) = At<unsigned>(self, 0x3c);
        } else if (word == -2) {
            At<unsigned>(self, 0x5c) =
                at + static_cast<unsigned>(
                         *reinterpret_cast<const int*>(at + 4u));
        } else {
            break;
        }
    }

    // 0x004BAEF7 -- retire every head record whose successor is done with.
    void* const lock = &At<unsigned char>(self, 0x04);
    ::nfs::thread::SystemMutex::Lock(lock);

    void* node = At<void*>(self, 0x68);
    while (At<void*>(node, 0x0c) != nullptr) {
        void* const next = At<void*>(node, 0x0c);
        if (At<int>(next, 0x04) == 1) {
            break;
        }

        // 0x004BAF19 -- the successor's end position has to lie in the span
        // the reader has already covered, which wraps when the cursor has not
        // yet passed the block end.
        const unsigned last = At<unsigned>(next, 0x124) - 1u;
        const unsigned start = At<unsigned>(self, 0x64);
        const unsigned cursor = At<unsigned>(self, 0x5c);
        bool covered;
        if (cursor > start) {
            covered = last < cursor && last >= start;
        } else {
            covered = last < cursor || last >= start;
        }
        if (!covered) {
            break;
        }

        // 0x004BAF38 -- unlink it and push it on the free list.
        if (node == At<void*>(self, 0x68)) {
            At<void*>(self, 0x68) = next;
        } else {
            At<void*>(At<void*>(node, 0x08), 0x0c) = next;
        }

        void* const previous = At<void*>(node, 0x08);
        if (node == At<void*>(self, 0x70)) {
            At<void*>(self, 0x70) = previous;
        } else {
            At<void*>(At<void*>(node, 0x0c), 0x08) = previous;
        }

        if (node == At<void*>(self, 0x6c)) {
            void* keep = At<void*>(node, 0x0c);
            if (keep == nullptr) {
                keep = At<void*>(node, 0x08);
            }
            At<void*>(self, 0x6c) = keep;
        }

        At<int>(node, 0x04) = 0;
        At<void*>(node, 0x0c) = At<void*>(self, 0x74);
        At<void*>(self, 0x74) = node;

        node = At<void*>(self, 0x68);
    }

    ::nfs::thread::SystemMutex::Unlock(lock);

    // 0x004BAF8E -- how much room the tail has, and whether the ring has to be
    // compacted to get any.
    const unsigned cursor = At<unsigned>(self, 0x5c);
    const unsigned blockEnd = At<unsigned>(self, 0x64);
    int room;
    if (cursor > blockEnd) {
        room = static_cast<int>(cursor - blockEnd - 0x41u);
    } else {
        room = static_cast<int>(At<unsigned>(self, 0x40) - blockEnd - 0x40u);
        if (room < At<int>(self, 0x18c)) {
            const int used =
                static_cast<int>(blockEnd - At<unsigned>(self, 0x60));
            const int kind = At<int>(At<void*>(self, 0x6c), 0x10);

            // 0x004BAFCA -- the block has to fit below the cursor, and a kind
            // other than one wants a further 0x40 bytes of slack.
            int free = static_cast<int>(cursor - At<unsigned>(self, 0x3c));
            if (kind != 1) {
                free -= 0x40;
            }
            if (free < used + 1) {
                At<int>(self, 0x44) = 2;
                return;
            }

            // 0x004BAFED -- a kind other than one keeps the block's offset
            // inside its 64-byte grid.
            const int misaligned = used % 64;
            if (misaligned == 0 || kind == 1) {
                At<unsigned>(self, 0x3c) = At<unsigned>(self, 0x38);
            } else {
                At<unsigned>(self, 0x3c) = At<unsigned>(self, 0x38) -
                                           static_cast<unsigned>(misaligned) +
                                           0x40u;
            }

            ::nfs::memory::PlatformBlockTransfers::Copy(
                reinterpret_cast<void*>(At<unsigned>(self, 0x3c)),
                reinterpret_cast<const void*>(At<unsigned>(self, 0x60)),
                static_cast<unsigned>(used));

            // 0x004BB023 -- the vacated block start becomes a wrap marker.
            const unsigned vacated = At<unsigned>(self, 0x60);
            *reinterpret_cast<int*>(vacated) = -1;
            *reinterpret_cast<int*>(vacated + 4u) = 8;

            const unsigned moved = At<unsigned>(self, 0x3c);
            const unsigned movedEnd = moved + static_cast<unsigned>(used);
            At<unsigned>(self, 0x60) = moved;
            At<unsigned>(self, 0x64) = movedEnd;

            if (*reinterpret_cast<const int*>(cursor) == -1) {
                room = static_cast<int>(At<unsigned>(self, 0x40) - movedEnd -
                                        0x40u);
                At<unsigned>(self, 0x5c) = moved;
            } else {
                room = static_cast<int>(cursor - movedEnd - 1u);
            }
        }
    }

    // 0x004BB05C -- a starved stream that has run past its allowance gives up
    // and stamps the moment it did.
    if (At<int>(self, 0x54) == 0 && wanted > At<int>(self, 0x4c) &&
        ::nfs::audio::WorldStreamingState::IsActiveFor(At<void*>(self, 0x30)) != 0) {
        ::nfs::CodeAt<ElapsedFn>(0x00462430u)(Global<int>(NFS_AT(bss_009120E8)));
        NFS_OBJ(bss_00911E98, .field_00) = 1;
        At<int>(self, 0x44) = 2;
        NFS_OBJ(bss_009120EC, .field_00) = ::nfs::CodeAt<StampFn>(0x0045ce40u)();
        return;
    }

    // 0x004BB0A9 -- whether the source sits inside the audio pool. Both range
    // tests jump away to the zero arm (`jbe 0x4BB0E4`, `jae 0x4BB0E4`), so the
    // flag is raised for a handle between the base and the end of the pool. A
    // zero handle takes the same arm: `je 0x4BB0C9` skips both tests.
    bool pooled = true;
    const unsigned handle = At<unsigned>(self, 0x17c);
    if (handle != 0) {
        const unsigned poolBase = reinterpret_cast<unsigned>(kPool->block);
        pooled = handle > poolBase &&
                 handle < poolBase + kPool->size;
    }
    if (pooled && (static_cast<int32_t>(NFS_OBJ(carLoaderStorage, .field_14)) != 0 ||
                   static_cast<int>(Global<unsigned>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_188))) != 0)) {
        NFS_OBJ(bss_00911EC0, .field_00) = 1;
    } else {
        NFS_OBJ(bss_00911EC0, .field_00) = 0;
    }
    NFS_OBJ(bss_00911E98, .field_00) = 0;

    const int least = At<int>(self, 0x18c);
    if (room < least) {
        At<int>(self, 0x44) = 2;
        return;
    }

    void* const current = At<void*>(self, 0x6c);
    if (At<int>(current, 0x10) == 1) {
        // 0x004BB109 -- a record of kind one already has its bytes in memory.
        const int origin = At<int>(self, 0x180);
        const int limit = At<int>(current, 0x11c);
        if (origin + room > limit) {
            At<int>(self, 0x188) = limit - origin;
        } else {
            At<int>(self, 0x188) = room;
        }

        const int chunk = At<int>(self, 0x188);
        ::nfs::memory::PlatformBlockTransfers::Copy(
            reinterpret_cast<void*>(At<unsigned>(self, 0x64)),
            reinterpret_cast<const void*>(At<unsigned>(current, 0x118)),
            static_cast<unsigned>(chunk));
        At<unsigned>(current, 0x118) += static_cast<unsigned>(chunk);
        ::nfs::CodeAt<FeedFn>(0x004badf0u)(0, 0, self);
        return;
    }

    // 0x004BB169 -- anything else is read in whole multiples of the least
    // chunk, and never less than one of them.
    if (room > least) {
        At<int>(self, 0x188) = (room / least) * least;
    } else {
        At<int>(self, 0x188) = least;
    }

    Global<unsigned char>(NFS_AT(bss_00911F94)) = 0;
    void* const request = ::nfs::CodeAt<PostReadFn>(0x007edb85u)(
        reinterpret_cast<void*>(At<unsigned>(self, 0x17c)),
        At<int>(self, 0x180),
        reinterpret_cast<void*>(At<unsigned>(self, 0x64)),
        At<int>(self, 0x188), wanted, self);
    At<void*>(self, 0x184) = request;
    if (request == nullptr) {
        return;
    }

    // 0x004BB1BF -- the original reaches 0x007EDABB by a tail jump that
    // rewrites its own two argument slots; with cdecl on both sides an
    // ordinary call says the same thing.
    ::nfs::CodeAt<QueueFn>(0x007edabbu)(request,
        CodeAddress<void*>(0x004badf0u));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004baec0, nfs::audio::restartstream);
NFS_DIAGNOSTIC_CODE(0x004baec0, nfs::audio::restartstream);
