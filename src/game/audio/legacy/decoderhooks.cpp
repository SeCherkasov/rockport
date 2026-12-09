#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio
namespace nfs::sweep16 {
}  // namespace nfs::sweep16
namespace nfs::video {
}  // namespace nfs::video



// Callbacks of the sound library's stream objects (unassigned_20/21.obj).
// None is reached by `call rel32`: each is stored as a code word into an
// object or a dispatch table by a body the tree files under audio --
// 0x00823681 by 0x0081F026 (audio/voice.cpp), 0x00827245 by 0x00825A7D
// and 0x00825ABA (audio/audio825a40.cpp), the rest into the second word
// of the object their constructor fills (0x00824799, 0x0082485E,
// 0x008258D1, 0x008259CC, 0x00826927, 0x00826C28).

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

// 0x008262BB -- calls the handler of entry `index`, cdecl, one word;
// answers the handler's result (audio/callhandler2.cpp).
using Handler823681Fn = int(int index);

// 0x00823681, 16 bytes. The signed half-word at +0x4 of the argument is
// handed to 0x008262BB and its answer passed on. cdecl, one word, bare
// `ret`.
int CallHandler_823681(void* record) {
    return ::nfs::CodeAt<Handler823681Fn>(0x008262bbu)(
        At<short>(record, 0x4));
}

// 0x00825957, 117 bytes. Turns `count` floats into signed 16-bit samples.
// First, when the object has a source at +0x8, that source's first word is
// called (flat: the source is its own first argument) with the count, the
// output, the input and the byte at +0x1A; a result of nought or below is
// the answer. Then each float gets 12582912.0 (1.5 * 2^23, ds:0x008C5DB8)
// added and is stored back over itself as a float; the low twenty bits of
// that word are the sample, saturated: above 0x7FFF and below 0xF8000 the
// sample is 0x7FFF when the bits are below 0x80000 and 0x8000 otherwise.
// The answer is the count. cdecl, four words, bare `ret`.
using Source825957Fn = int(void* source, int count, short* out, float* in,
                           unsigned flag);

int ToSamples_825957(void* object, int count, float* in, short* out) {
    void* const source = At<void*>(object, 0x8);
    if (source != nullptr) {
        const int got = (*static_cast<Source825957Fn**>(source))(
            source, count, out, in, At<unsigned char>(object, 0x1a));
        if (got <= 0) {
            return got;
        }
    }
    float* const end = in + count;
    for (float* here = in; here < end; ++here, ++out) {
        ::nfs::StoreWord<float>(
            here, 0, *here + NFS_OBJ(rdata_008C5DB8));
        unsigned bits = At<unsigned>(here, 0) & 0xfffffu;
        if (bits > 0x7fffu && bits < 0xf8000u) {
            bits = bits < 0x80000u ? 0x7fffu : 0xffff8000u;
        }
        *out = static_cast<short>(bits);
    }
    return count;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00823681, nfs::audio::CallHandler_823681);
NFS_DIAGNOSTIC_CODE(0x00823681, nfs::audio::CallHandler_823681);
NFS_BIND_CODE(0x00825957, nfs::audio::ToSamples_825957);
NFS_DIAGNOSTIC_CODE(0x00825957, nfs::audio::ToSamples_825957);
