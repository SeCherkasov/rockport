#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// FindTaggedEntry, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace

// 0x006FF490. A key looked up in the sorted block of sixteen byte entries the
// table keeps from +0x58, the count at +0x54. The key is built out of two
// words the caller passes by pointer -- the first shifted a whole byte up --
// and the entries hold theirs at +0x00.
//
// The search is the halving the original wrote and not a tidier one: it stops
// as soon as the middle stands on either edge, so the three candidates it can
// leave behind are all tried by hand afterwards. An entry whose +0x04 is zero
// counts as not found, and the answer that comes back is either zero with the
// caller's three words filled in or minus one with them cleared.
int FindTaggedEntry_6ff490(void* table, const unsigned* group,
                           const unsigned* item, void* result) {
    const unsigned key = (*group << 24) + *item;
    unsigned char* const entries = static_cast<unsigned char*>(table) + 0x58;

    int low = 0;
    int high = At<int>(table, 0x54) - 1;
    int mid = high >> 1;
    unsigned probe = At<unsigned>(entries + 0x10 * mid, 0);
    for (;;) {
        if (probe == key || mid == low || mid == high) {
            break;
        }
        if (probe < key) {
            low = mid;
        } else {
            high = mid;
        }
        mid = (high + low) >> 1;
        probe = At<unsigned>(entries + 0x10 * mid, 0);
    }

    int index;
    if (At<unsigned>(entries + 0x10 * mid, 0) == key) {
        index = mid;
    } else if (At<unsigned>(entries + 0x10 * low, 0) == key) {
        index = low;
    } else if (At<unsigned>(entries + 0x10 * high, 0) == key) {
        index = high;
    } else {
        index = -1;
    }

    if (index >= 0) {
        unsigned char* const found = entries + 0x10 * index;
        if (At<int>(found, 0x04) != 0) {
            At<unsigned char*>(result, 0x00) =
                static_cast<unsigned char*>(table) + At<unsigned>(found, 0x08);
            At<int>(result, 0x04) = At<int>(found, 0x04);
            At<int>(result, 0x08) = At<int>(found, 0x0c);
            return 0;
        }
    }

    At<int>(result, 0x00) = 0;
    At<int>(result, 0x08) = 0;
    At<int>(result, 0x04) = -1;
    return -1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff490, nfs::audio::FindTaggedEntry_6ff490);
NFS_DIAGNOSTIC_CODE(0x006ff490, nfs::audio::FindTaggedEntry_6ff490);
