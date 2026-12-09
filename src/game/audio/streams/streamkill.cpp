#include "game/audio/streams/stream_request_lifecycle.h"
#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// STREAM_kill, zEAXSound.obj.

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

// 0x004C48C0. Winding a stream down: every request still in flight on the
// stream is cancelled, the requests themselves go back on the free list, the
// ring buffer is emptied and, if the stream was in state 2, its tail block is
// either folded away entirely or padded out to the next sixty-four bytes.
//
// The argument is a handle, and the stream itself is its first word. The tag
// 'STRM' at the head of the stream is what says the handle is still live.
//
// The layout read here:
//   +0x00  'STRM'
//   +0x28  array of 0x10-byte descriptors, +0x2C its count
//   +0x30  array of 0x10-byte entries the loop below clears at +8 of each
//   +0x34  count of that array
//   +0x38  base of the ring, +0x3C its read point
//   +0x44  state, +0x4C and +0x184 the pair the low-water callback takes
//   +0x50  low-water mark, +0x54 the flag it sets, +0x58 bytes outstanding
//   +0x5C  first live block of the ring, +0x60 its write point
//   +0x68  head of the in-flight list, +0x6C its tail, +0x70 its cursor
//   +0x74  head of the free list
//
// The cancel loop is written the way the original writes it: after
// 0x004C4690 has cancelled the request at the cursor, the cursor is reloaded
// and read again with no test against null. The list cannot empty under it --
// cancelling moves the request to a state that is neither 1 nor 2 -- and a
// test here would be a test the original does not make.
//
// The unlink loop below it is likewise literal in one place that reads as
// dead code: `cmp eax,[esi+0x68]` right after `mov eax,[esi+0x68]` compares a
// value with itself, so only the equal arm can ever run. MSVC emitted the
// other arm from an inlined list-erase; it is left out rather than written as
// an unreachable branch.
void STREAM_kill(void* handle) {
    unsigned tail_size = 0;

    if (handle == 0) {
        return;
    }

    void* const stream = At<void*>(handle, 0);
    if (At<unsigned>(stream, 0) != 0x4d525453u) {  // 'STRM'
        return;
    }

    void* pending = At<void*>(stream, 0x70);
    if (pending == 0) {
        return;
    }

    for (;;) {
        const int state = At<int>(pending, 4);
        if (state != 1 && state != 2) {
            break;
        }
        StreamRequestLifecycle::CancelRequest(handle, At<unsigned>(pending, 0));
        pending = At<void*>(stream, 0x70);
    }

    if (At<void*>(stream, 0x68) != At<void*>(stream, 0x6c)) {
        do {
            void* const node = At<void*>(stream, 0x68);
            At<void*>(stream, 0x68) = At<void*>(node, 0xc);

            void* const next = At<void*>(node, 8);
            if (node == At<void*>(stream, 0x70)) {
                At<void*>(stream, 0x70) = next;
            } else {
                At<void*>(At<void*>(node, 0xc), 8) = next;
            }

            if (node == At<void*>(stream, 0x6c)) {
                void* const behind = At<void*>(node, 0xc);
                At<void*>(stream, 0x6c) =
                    (behind == 0) ? At<void*>(node, 8) : behind;
            }

            At<int>(node, 4) = 0;
            At<void*>(node, 0xc) = At<void*>(stream, 0x74);
            At<void*>(stream, 0x74) = node;
        } while (At<void*>(stream, 0x68) != At<void*>(stream, 0x6c));
    }

    At<int>(At<void*>(stream, 0x6c), 4) = 4;

    // The entry array cleared one field at a time. Written out as the original
    // walks it -- an index and a byte offset of sixteen a turn -- rather than
    // as a fill, because the count is read back from the stream on every turn.
    {
        int index = 0;
        if (At<int>(stream, 0x34) > 0) {
            unsigned offset = 0;
            do {
                At<int>(At<void*>(stream, 0x30), offset + 8) = 0;
                const int count = At<int>(stream, 0x34);
                ++index;
                offset += 0x10;
                if (index >= count) {
                    break;
                }
            } while (true);
        }
    }

    using LockFn = void NFS_THISCALL(void*);
    void* const guard = &At<unsigned char>(stream, 4);

    const int before_outstanding = At<int>(stream, 0x58);
    ::nfs::thread::SystemMutex::Lock(guard);
    const int outstanding = At<int>(stream, 0x58);
    const int after = outstanding - before_outstanding;
    At<int>(stream, 0x58) = after;
    ::nfs::thread::SystemMutex::Unlock(guard);

    const int mark = At<int>(stream, 0x50);
    if (outstanding >= mark && after < mark) {
        const int state = At<int>(stream, 0x44);
        At<int>(stream, 0x54) = 1;
        if (state == 1) {
            // 0x007EDB0E is cdecl with two words on the stack, the second
            // of them read as a byte.
            using NotifyFn = int(void*, int);
            ::nfs::CodeAt<NotifyFn>(0x007edb0eu)(At<void*>(stream, 0x184),
                                          At<int>(stream, 0x4c));
        }
    }

    unsigned char* block = At<unsigned char*>(stream, 0x5c);
    if (block != At<unsigned char*>(stream, 0x60)) {
        do {
            if (At<int>(block, 0) == -1) {
                // The ring wraps here, and the walk does not end: the
                // original moves the cursor to the ring base at +0x3C and
                // jumps to the loop *condition* -- `mov eax,[esi+0x3c]` at
                // 0x004C49F5 then `jmp 0x004C4A12`, which is the `cmp
                // eax,[esi+0x60]` -- so the blocks between the base and +0x60
                // are marked too.
                //
                // Written as a `break` the walk stopped at the first wrap
                // marker. Those blocks kept their live tag in the top byte of
                // +0x4, and `Advance_4b3030` follows exactly that tag: it
                // compares `[record+4] & 0xFF000000` against `[self+4] << 24`
                // and steps by `[record+4] & 0xFFFFFF`. So it walked into
                // space the stream had already given up and read 0xAAAAAAAA,
                // the heap's own fill, at which point the step took the cursor
                // anywhere. The `break` also left the cursor equal to the ring
                // base rather than to +0x60, which sent the tail below into
                // the reset arm instead of the padding one.
                block = At<unsigned char*>(stream, 0x3c);
            } else {
                const unsigned size = At<unsigned>(block, 4) & 0xffffffu;
                At<int>(block, 0) = -2;
                At<unsigned>(block, 4) = size;
                tail_size = size;
                block += size;
            }
        } while (block != At<unsigned char*>(stream, 0x60));
    }

    if (At<int>(stream, 0x44) != 2) {
        return;
    }

    if (block == At<unsigned char*>(stream, 0x3c)) {
        unsigned char* const base = At<unsigned char*>(stream, 0x38);
        At<unsigned char*>(stream, 0x60) = base;
        At<unsigned char*>(stream, 0x3c) = base;
        At<int>(stream, 0x44) = 0;
        return;
    }

    unsigned pad =
        0x40u - (reinterpret_cast<unsigned>(At<unsigned char*>(stream, 0x60)) &
                 0x3fu);
    if (pad == 0x40u) {
        pad = 0;
    }
    unsigned char* const last = At<unsigned char*>(stream, 0x60) - tail_size;
    At<unsigned>(last, 4) = tail_size + pad;
    At<unsigned char*>(stream, 0x60) = At<unsigned char*>(stream, 0x60) + pad;
    At<int>(stream, 0x44) = 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004c48c0, nfs::audio::STREAM_kill);
NFS_DIAGNOSTIC_CODE(0x004c48c0, nfs::audio::STREAM_kill);
