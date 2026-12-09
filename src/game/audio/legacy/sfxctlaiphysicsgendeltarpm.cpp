#include "game/audio/state/listener_vectors.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::audio {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x004B0790. Measures the thing it is given against every entry of one of two
// tables -- which table the flag picks -- and answers which of the two globals
// at 0x009142D0 the measurements point at, along with a nought or a one
// written back through the third argument.
//
// The stack holds room for exactly two measurements, and the tail reads
// exactly two, so the count at 0x008EF998 is one or two and nothing else. With
// one, the second measurement stays at the minus one it was set to and the
// tail always takes the plain answer.
//
// The comparisons are worth reading twice, because the answer is not the one
// the shape suggests: the second slot is answered only when the *first*
// measurement is the larger, and every other outcome -- equal, smaller, a
// second measurement below nought, no measurements at all -- gives the first.
// Written as it is because that is what the parity tests say, not because it
// reads the way one would write it.
//
// A count of nought returns nothing at all and does not touch the flag.
void* PickBetterOfTwo_4b0790(void* subject, unsigned char alternate,
                             int* chosen) {
    float measured[2];
    measured[0] = -1.0f;
    measured[1] = -1.0f;

    int count = *reinterpret_cast<const int*>(NFS_AT_INT(data_008EF998));
    if (count == 0) {
        return nullptr;
    }

    using MeasureFn = float(const void*, void*);
    if (count > 0) {
        int at = 0;
        unsigned step = 0;
        do {
            const void* const entry =
                alternate != 0
                    ? reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::ListenerVectors().points) + step)
                    : reinterpret_cast<const void*>(NFS_AT_INT(bss_00914560) + step);
            measured[at] = ::nfs::CodeAt<MeasureFn>(0x0045f340u)(entry, subject);
            count = *reinterpret_cast<const int*>(NFS_AT_INT(data_008EF998));
            ++at;
            step += 0x10;
        } while (at < count);

        if (!(measured[0] < measured[1]) &&
            !(measured[1] < Constant(NFS_AT_INT(sharedFloatZero))) &&
            measured[1] < measured[0]) {
            *chosen = 1;
            return At<void*>(*reinterpret_cast<void**>(NFS_AT_INT(bss_009142D4)), 0x34);
        }
    }

    *chosen = 0;
    return At<void*>(*reinterpret_cast<void**>(NFS_AT_INT(bss_009142D0)), 0x34);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b0790, nfs::audio::PickBetterOfTwo_4b0790);
NFS_DIAGNOSTIC_CODE(0x004b0790, nfs::audio::PickBetterOfTwo_4b0790);
