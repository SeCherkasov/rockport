#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void MultiplyAdd4Through(float* result, const float* base, const float* direction, float scale);
}  // namespace nfs::math



// TakeFourControlPoints, zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace


// 0x00649660, 325 bytes, thiscall, `ret 8`. Four control points taken out of
// the table at +0x24 starting at `first` and written as four-word vectors
// into `taken`. The point count is the word at +0x1E and the loop runs four
// times whatever it holds (0x0064969D seeds the counter with 4).
//
// The two ends are not clamped but carried. Below -1 (0x006496A5, a signed
// compare against -1) the point is the first one carried away from the second
// as far as the index stands below the table; above the count (0x006496F5)
// it is the last one carried away from the one before it. In between the
// point is copied straight out of the table, and the index the original does
// that for runs from -1 to the count inclusive -- one step past the table at
// either end, which is the original's own reach and is transcribed as it
// stands.
//
// The copy is not one kind of copy. 0x0064975E reads the first and the last
// word with `mov` and the middle two with `fld`/`fstp`, and a signalling
// not-a-number that goes through the coprocessor comes out quiet. All four
// are read before any of them is written, so a destination lying inside the
// table sees the point it started with.
//
// 0x0045F680 is ours (nfs::math::MultiplyAdd4Through), so the call goes
// through the address the original called: `out[i] = base[i] + delta[i]*s`.
void NFS_THISCALL TakeFourControlPoints_649660(void* self, void* taken,
                                               int first) {
    using MultiplyAddFn = void(float* out, const float* base,
                               const float* delta, float scale);

    const int count = At<unsigned short>(self, 0x1e);
    unsigned char* const table = At<unsigned char*>(self, 0x24);
    unsigned char* out = static_cast<unsigned char*>(taken);

    int index = first;
    for (int remaining = 4; remaining != 0; --remaining) {
        float delta[4];
        if (index < -1) {
            // 0x006496AA..0x006496D2.
            unsigned char* const second = table + 0x10;
            delta[0] = At<float>(table, 0x00) - At<float>(second, 0x00);
            delta[1] = At<float>(table, 0x04) - At<float>(second, 0x04);
            delta[2] = At<float>(table, 0x08) - At<float>(second, 0x08);
            delta[3] = At<float>(table, 0x0c) - At<float>(second, 0x0c);
            ::nfs::Named<MultiplyAddFn>(&::nfs::math::MultiplyAdd4Through)(
                reinterpret_cast<float*>(out),
                reinterpret_cast<const float*>(table), delta,
                static_cast<float>(-index));
        } else if (index > count) {
            // 0x00649705..0x0064973E.
            unsigned char* const last = table + (count - 1) * 0x10;
            unsigned char* const before = table + (count - 2) * 0x10;
            delta[0] = At<float>(last, 0x00) - At<float>(before, 0x00);
            delta[1] = At<float>(last, 0x04) - At<float>(before, 0x04);
            delta[2] = At<float>(last, 0x08) - At<float>(before, 0x08);
            delta[3] = At<float>(last, 0x0c) - At<float>(before, 0x0c);
            ::nfs::Named<MultiplyAddFn>(&::nfs::math::MultiplyAdd4Through)(
                reinterpret_cast<float*>(out),
                reinterpret_cast<const float*>(last), delta,
                static_cast<float>(index - count + 1));
        } else {
            // 0x0064975E..0x0064977B, in the original's own order: every word
            // read, then every word written.
            unsigned char* const point = table + index * 0x10;
            const unsigned fourth = At<unsigned>(point, 0x0c);
            const float second = At<float>(point, 0x04);
            const float third = At<float>(point, 0x08);
            const unsigned firstWord = At<unsigned>(point, 0x00);
            At<float>(out, 0x04) = second;
            At<unsigned>(out, 0x00) = firstWord;
            At<float>(out, 0x08) = third;
            At<unsigned>(out, 0x0c) = fourth;
        }
        ++index;
        out += 0x10;
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00649660, nfs::math::TakeFourControlPoints_649660);
NFS_DIAGNOSTIC_CODE(0x00649660, nfs::math::TakeFourControlPoints_649660);
