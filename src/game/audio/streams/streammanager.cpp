#include "game/memory/pools/platform_block_transfers.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "platform/win32/strmtrap.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Wave 13, part G.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004B2BA0. Lays a stream manager out inside a block of memory the caller
// owns, and answers where its channel table ended up -- or 0 when the block is
// too small or one of the counts is out of range.
//
// The five arguments are the buffer count, the number of buffers, the number of
// channels, the block, and the block's size. What the layout needs before any
// of it is usable is
//
//     (channels + 29) * 16 + buffers * 12 + count * 0x128
//
// and at least 0x1800 bytes have to be left over after that. Then count has to
// sit in 2..0x100, buffers in 1..0x10, and channels in 1..buffers. Every one of
// those refusals answers 0 and leaves the block untouched.
//
// Past them the block becomes:
//
//   +0x000  the tag 'STRM' as a word, 0x4D525453
//   +0x004  a critical section, handed to the import thunk at 0x007EC1A7,
//           which adds four to ecx and forwards -- so the section itself is at
//           +0x8 and the thunk is called with +0x4
//   +0x020  the ring of `count` records, 0x128 bytes each, at +0x190
//   +0x024  count
//   +0x028  the buffer table, `buffers` entries of 12 bytes
//   +0x02C  buffers
//   +0x030  the channel table, `channels` entries of 16 bytes
//   +0x034  channels
//   +0x038, +0x03C, +0x05C, +0x060, +0x064  the free space that follows the
//           channel table, rounded up to the next 0x40 boundary
//   +0x040  one past the end of the whole block
//   +0x048  0x96 and +0x04C 0x32, two fixed limits
//   +0x074  the ring again
//   +0x078  0x104 bytes handed to 0x007F0DF9 to be prepared
//   +0x18C  a chunk size picked off the leftover room: 0x800 below 0x4000,
//           then 0x1000, 0x2000, 0x4000 and 0x8000 at 0x8000, 0x10000 and
//           0x18000
//
// The three tables are then filled. The ring is a singly linked list -- record
// i holds its own index at +0, zero at +4 and the address of record i+1 at
// +0xC -- and the last record's +0xC is cleared afterwards by a separate store
// that reaches it as `ring + count * 0x128 - 0x11C`, which is +0xC of the last
// record. Buffer entries get {0, 0, 1} and channel entries get {the manager,
// one-based index, 0}.
//
// cdecl, five arguments, `ret`.
void* CreateStreamManager_4b2ba0(int count, int buffers, int channels,
                                 void* block, int size) {
    const int ring_bytes = count * 0x128;
    const int needed = (channels + 0x1d) * 16 + buffers * 12 + ring_bytes;
    const int room = size - needed;

    if (room < 0x1800) {
        return nullptr;
    }
    if (count < 2 || count > 0x100) {
        return nullptr;
    }
    if (buffers < 1 || buffers > 0x10) {
        return nullptr;
    }
    if (channels < 1 || channels > buffers) {
        return nullptr;
    }

    unsigned char* const self = static_cast<unsigned char*>(block);
    At<unsigned>(self, 0) = 0x4d525453u;
    ::nfs::thread::SystemMutex::Initialize(self + 4);

    At<int>(self, 0x2c) = buffers;
    At<int>(self, 0x34) = channels;

    unsigned char* const ring = self + 0x190;
    unsigned char* const buffer_table = ring + ring_bytes;
    At<unsigned char*>(self, 0x28) = buffer_table;

    unsigned char* const channel_table = buffer_table + buffers * 12;
    At<unsigned char*>(self, 0x30) = channel_table;

    unsigned char* const spare = reinterpret_cast<unsigned char*>(
        ((reinterpret_cast<unsigned>(channel_table) + channels * 16u) &
         0xffffffc0u) +
        0x40u);
    At<unsigned char*>(self, 0x38) = spare;
    At<unsigned char*>(self, 0x3c) = spare;
    At<unsigned char*>(self, 0x5c) = spare;
    At<unsigned char*>(self, 0x60) = spare;
    At<unsigned char*>(self, 0x64) = spare;

    At<unsigned char*>(self, 0x20) = ring;
    At<int>(self, 0x24) = count;
    At<unsigned char*>(self, 0x40) = self + size;
    At<int>(self, 0x44) = 0;
    At<int>(self, 0x48) = 0x96;
    At<int>(self, 0x4c) = 0x32;
    At<int>(self, 0x50) = 0;
    At<int>(self, 0x54) = 0;
    At<int>(self, 0x58) = 0;
    At<int>(self, 0x68) = 0;
    At<int>(self, 0x6c) = 0;
    At<int>(self, 0x70) = 0;
    At<unsigned char*>(self, 0x74) = ring;

    ::nfs::memory::PlatformBlockTransfers::Clear(self + 0x78, 0x104);

    At<int>(self, 0x17c) = 0;
    if (room < 0x4000) {
        At<int>(self, 0x18c) = 0x800;
    } else if (room < 0x8000) {
        At<int>(self, 0x18c) = 0x1000;
    } else if (room < 0x10000) {
        At<int>(self, 0x18c) = 0x2000;
    } else if (room < 0x18000) {
        At<int>(self, 0x18c) = 0x4000;
    } else {
        At<int>(self, 0x18c) = 0x8000;
    }

    if (count > 0) {
        int offset = 0;
        for (int index = 0; index < count; ++index) {
            unsigned char* const record = At<unsigned char*>(self, 0x20) + offset;
            At<int>(record, 0) = index;
            At<int>(record, 4) = 0;
            unsigned char* const next =
                At<unsigned char*>(self, 0x20) + offset + 0x128;
            offset += 0x128;
            At<unsigned char*>(record, 0xc) = next;
        }
    }
    // The tail of the list, reached the way the original reaches it: the ring
    // plus the whole ring length, less 0x11C, which is +0xC of the last record.
    *reinterpret_cast<int*>(At<unsigned char*>(self, 0x20) + ring_bytes -
                            0x11c) = 0;

    if (buffers > 0) {
        int left = buffers;
        int offset = 0;
        do {
            unsigned char* const entry = At<unsigned char*>(self, 0x28) + offset;
            offset += 0xc;
            --left;
            ::nfs::StoreWord<int>(entry, 0, 0);
            At<int>(entry, 4) = 0;
            At<int>(entry, 8) = 1;
        } while (left != 0);
    }

    if (channels > 0) {
        int index = 0;
        int offset = 0;
        do {
            unsigned char* const entry = At<unsigned char*>(self, 0x30) + offset;
            ++index;
            offset += 0x10;
            At<unsigned char*>(entry, 0) = self;
            At<int>(entry, 4) = index;
            At<int>(entry, 8) = 0;
        } while (index < channels);
    }

    // Off unless nfsmw_decomp.cfg says `strmtrap`.
    if (::nfs::StreamTrapOn()) {
        ::nfs::NoteStreamMade(block, size, channels,
                              At<unsigned char*>(self, 0x30),
                              __builtin_return_address(0));
    }
    return At<unsigned char*>(self, 0x30);
}

NFS_BIND_CODE(0x004b2ba0, nfs::audio::CreateStreamManager_4b2ba0);
NFS_DIAGNOSTIC_CODE(0x004b2ba0, nfs::audio::CreateStreamManager_4b2ba0);

}  // namespace nfs::audio
