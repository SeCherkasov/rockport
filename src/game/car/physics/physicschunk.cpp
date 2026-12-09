#include "game/containers/pair_sequence.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// zPhysics chunk bodies: an index of the sub-chunks of one loaded chunk.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006870E0, 344 bytes. Constructor over a loaded chunk (its caller is
// 0x00687240, slot 22 of the loader table 0x008F7DD8). +0x08 keeps the
// chunk; the 8-byte-entry vector at +0x0C starts empty and is reserved
// (0x00682D70) for the number of sub-chunks (each is 8 bytes of header,
// size at +4). The data of every sub-chunk sits 16-aligned after its
// header and starts with its key. A key already present (lower bound,
// equal key) with a non-zero second word is left alone; otherwise the
// data is fixed up (0x0066A7D0) and {key, data} is inserted at the upper
// bound of the key re-read after the fix-up (0x00681E20, one entry). The
// EH frame only unwinds. Thiscall, `ret 0x4`.
using Index6870e0ReserveFn = void NFS_THISCALL(void* vector, unsigned count);
using Index6870e0FixFn = void NFS_THISCALL(void* data);

void* NFS_THISCALL Construct_6870e0(void* self, unsigned char* chunk) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    unsigned char* const vector = at + 0xc;
    At<unsigned char*>(at, 0x8) = chunk;
    ::nfs::StoreWord<void*>(vector, 0x4, nullptr);
    ::nfs::StoreWord<void*>(vector, 0x8, nullptr);
    ::nfs::StoreWord<void*>(vector, 0xc, nullptr);
    unsigned char* const end = chunk + At<int>(chunk, 0x4) + 8;
    unsigned char* const first = chunk + 8;
    unsigned count = 0;
    for (unsigned char* p = first; p < end; p = p + At<int>(p, 0x4) + 8) {
        ++count;
    }
    CodeAt<Index6870e0ReserveFn>(0x00682d70u)(vector, count);
    for (unsigned char* p = first; p < end; p = p + At<int>(p, 0x4) + 8) {
        unsigned* const data = reinterpret_cast<unsigned*>(
            reinterpret_cast<unsigned>(p + 0x17) & 0xfffffff0u);
        const unsigned key = *data;
        unsigned* low = At<unsigned*>(vector, 0x4);
        int n = static_cast<int>(At<unsigned char*>(vector, 0x8) -
                                 reinterpret_cast<unsigned char*>(low)) >> 3;
        while (n > 0) {
            const int half = n / 2;
            if (low[half * 2] < key) {
                low = low + half * 2 + 2;
                n = n - half - 1;
            } else {
                n = half;
            }
        }
        if (low != At<unsigned*>(vector, 0x8) && low[0] == key &&
            low[1] != 0) {
            continue;
        }
        CodeAt<Index6870e0FixFn>(0x0066a7d0u)(data);
        unsigned entry[2];
        entry[0] = *data;
        entry[1] = reinterpret_cast<unsigned>(data);
        unsigned* high = At<unsigned*>(vector, 0x4);
        n = static_cast<int>(At<unsigned char*>(vector, 0x8) -
                             reinterpret_cast<unsigned char*>(high)) >> 3;
        while (n > 0) {
            const int half = n / 2;
            if (entry[0] < high[half * 2]) {
                n = half;
            } else {
                high = high + half * 2 + 2;
                n = n - half - 1;
            }
        }
        ::nfs::containers::PairSequence::InsertPooled(reinterpret_cast<::nfs::containers::PairSequenceState*>(vector), high, 1u, entry);
    }
    return self;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006870E0, nfs::car::Construct_6870e0);
NFS_DIAGNOSTIC_CODE(0x006870E0, nfs::car::Construct_6870e0);
