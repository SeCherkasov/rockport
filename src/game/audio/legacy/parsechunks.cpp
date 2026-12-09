#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/win32/strmtrap.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// parsechunks, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x004B27D0. One turn of the ring reader: the block at the read point is
// claimed, matched against the table of registered consumers, handed over
// under the stream's own lock, and the read point moved past it. The answer is
// 1 when the block turned out to be the end marker the writer parks there,
// and 0 in every other case.
//
// The argument arrives in eax. MSVC handed it out that way and no standard
// convention says so, which is what `NFS_REGPARM3` is for: with one parameter
// it names eax and nothing else. The caller at 0x004BAE5A loads it with
// `mov eax,esi` right before the call and does not read the answer back.
//
// The layout read here, all of it off the stream:
//   +0x04  the critical section 0x007EC1BD and 0x007EC1C8 take
//   +0x28  table of 0x0C-byte consumers { mask, match, index }, +0x2C count
//   +0x30  array of 0x10-byte consumer records, indexed from one
//   +0x50  low-water mark, +0x54 the flag it sets, +0x58 bytes outstanding
//   +0x60  read point, +0x64 write point, +0x6C the device
//
// A block is `{ unsigned kind; unsigned size_and_owner; }`: the top byte of
// the second word carries the consumer index and the rest the length. A block
// whose top byte is already set is one the reader has finished with, and it is
// reset to the device's idle kind and a length of eight before it is looked
// at again.
//
// The two `0x3F` roundings are the same one twice: a block whose kind is the
// device's idle kind is grown so that the read point lands on sixty-four, and
// the growth is measured from where the read point stands, not from zero.
int NFS_REGPARM3 parsechunks(void* stream) {
    void* const device = At<void*>(stream, 0x6c);

    for (;;) {
        if (static_cast<int>(At<unsigned>(stream, 0x64) -
                             At<unsigned>(stream, 0x60)) < 8) {
            return 0;
        }

        unsigned* const block =
            reinterpret_cast<unsigned*>(At<unsigned>(stream, 0x60));
        int size = static_cast<int>(block[1]);
        if ((size & 0xff000000) != 0) {
            block[0] = At<unsigned>(device, 0x120);
            size = 8;
            block[1] = 8;
        }

        const unsigned read_point = At<unsigned>(stream, 0x60);
        if (read_point + static_cast<unsigned>(size) >
            At<unsigned>(stream, 0x64)) {
            return 0;
        }

        const unsigned kind = block[0];
        if (kind == At<unsigned>(device, 0x120)) {
            const unsigned phase = read_point & 0x3fu;
            size = static_cast<int>(
                ((phase + static_cast<unsigned>(size) + 0x3fu) & 0xffffffc0u) -
                phase);
        }

        // The consumer table, walked with its count reread each turn. A block
        // that matches nothing keeps the -2 the original loads at 0x004B2865;
        // a block that matches an entry whose index is negative keeps that
        // index, and both take the same arm below. The difference shows only
        // in the last statement of the body, where the index is shifted into
        // the top byte of the block header.
        int consumer = -2;
        {
            int index = 0;
            if (At<int>(stream, 0x2c) > 0) {
                const unsigned* entry = At<const unsigned*>(stream, 0x28);
                do {
                    if ((entry[0] & kind) == entry[1]) {
                        consumer = static_cast<int>(entry[2]);
                        break;
                    }
                    const int limit = At<int>(stream, 0x2c);
                    ++index;
                    entry += 3;
                    if (index >= limit) {
                        break;
                    }
                } while (true);
            }
        }

        using LockFn = void NFS_THISCALL(void*);
        void* const guard = &At<unsigned char>(stream, 4);
        int taken;

        if (consumer >= 0) {
            block[1] = (static_cast<unsigned>(consumer) << 24) |
                       static_cast<unsigned>(size);
            ::nfs::thread::SystemMutex::Lock(guard);
            taken = (At<int>(device, 4) == 4) ? 1 : 0;
            if (taken == 0) {
                unsigned char* const record =
                    At<unsigned char*>(stream, 0x30) +
                    (static_cast<unsigned>(consumer) << 4) - 0x10;
                const int held = At<int>(record, 8) + size;
                // The reader 0x004B3030 polls +0x08 without this lock and
                // then trusts +0x0C, so the two stores stay back to back as
                // at 0x004B28D7/0x004B28E0. Anything called between them --
                // even StreamTrapOn() -- let the video thread see the count
                // with a stale cursor (0xEEEEEEEE, 27 September 2026).
                // The trap, off unless nfsmw_decomp.cfg says `strmtrap`,
                // therefore looks before the count is published.
                if (held == size && ::nfs::StreamTrapOn()) {
                    ::nfs::NoteCursorStored(record, block);
                }
                At<int>(record, 8) = held;
                if (held == size) {
                    At<unsigned*>(record, 0xc) = block;
                }

                At<unsigned>(stream, 0x60) =
                    At<unsigned>(stream, 0x60) + static_cast<unsigned>(size);
                const int mark = At<int>(stream, 0x50);
                const int before = At<int>(stream, 0x58);
                const int after = before + size;
                At<int>(stream, 0x58) = after;
                if (before < mark && after >= mark) {
                    At<int>(stream, 0x54) = 0;
                }
            }
        } else {
            ::nfs::thread::SystemMutex::Lock(guard);
            taken = (At<int>(device, 4) == 4) ? 1 : 0;
            if (taken == 0) {
                block[0] = 0xfffffffeu;
                At<unsigned>(stream, 0x60) =
                    At<unsigned>(stream, 0x60) + static_cast<unsigned>(size);
            }
        }

        ::nfs::thread::SystemMutex::Unlock(guard);

        if (taken == 0) {
            if (block[0] == At<unsigned>(device, 0x120)) {
                return 1;
            }
            if (static_cast<int>(At<unsigned>(stream, 0x64) -
                                 At<unsigned>(stream, 0x60)) < 8) {
                return 0;
            }
            continue;
        }

        if (block[0] == At<unsigned>(device, 0x120)) {
            return 0;
        }
        const unsigned phase = At<unsigned>(stream, 0x60) & 0x3fu;
        block[1] = (((phase + static_cast<unsigned>(size) + 0x3fu) &
                     0xffffffc0u) -
                    phase) |
                   (static_cast<unsigned>(consumer) << 24);
        return 0;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b27d0, nfs::audio::parsechunks);
NFS_DIAGNOSTIC_CODE(0x004b27d0, nfs::audio::parsechunks);
