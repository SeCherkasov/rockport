#if defined(__x86_64__)
#include "game/anim/blending/blend_orchestration.h"
#include "game/math/calculation.h"
#include "game/math/quaternions/quaternion_math.h"
#include <bit>
namespace nfs::anim {
namespace {
void Build(void* out, const void* record) {
    const auto* p = static_cast<const unsigned*>(record);
    math::ScaledQuaternionArgsToAffine(out, std::bit_cast<float>(p[0]), std::bit_cast<float>(p[1]),
                                       std::bit_cast<float>(p[2]), std::bit_cast<float>(p[4]),
                                       std::bit_cast<float>(p[5]), std::bit_cast<float>(p[6]),
                                       std::bit_cast<float>(p[7]), int(p[8]), int(p[9]), int(p[10]));
}
} // namespace
void BlendTracks(BlendWindowState& self, BlendTrackBinding& first, unsigned firstStart,
                 BlendTrackBinding& second, unsigned secondStart, int index, float from, unsigned to,
                 unsigned length) {
    math::WithPrecision([&]<class Real>() {
        volatile float a = Real(from) - std::bit_cast<float>(firstStart),
                       b = Real(std::bit_cast<float>(to)) - std::bit_cast<float>(firstStart);
        first.interval(first.owner, a, b, self.firstRecords);
        volatile float c = Real(from) - std::bit_cast<float>(secondStart),
                       d = Real(std::bit_cast<float>(to)) - std::bit_cast<float>(secondStart);
        second.interval(second.owner, c, d, self.secondRecords);
        float near[16], far[16];
        const unsigned offset = unsigned(index) * 48u;
        Build(near, static_cast<const unsigned char*>(self.firstRecords) + offset);
        Build(far, static_cast<const unsigned char*>(self.secondRecords) + offset);
        TurnBetweenRows(near, far, self.transform);
        self.next = Real(std::bit_cast<float>(to)) + std::bit_cast<float>(length);
        self.index = index;
        self.second = &second;
        self.firstStart = firstStart;
        self.first = &first;
        self.secondStart = secondStart;
        self.end = to;
        self.length = length;
    });
}
} // namespace nfs::anim

#else
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
void TurnBetweenRows_49a1a0(void* first, void* second, void* out);
}  // namespace nfs::anim
namespace nfs::math {
}  // namespace nfs::math



// A blend of two animation tracks sampled over the same window.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Slot `offset` of the table in the object's first word.
template <class Fn>
Fn* Slot4a5d90(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(At<unsigned char*>(object, 0x0) + offset);
}

using Sample4a5d90Fn = void NFS_THISCALL(void* track, float from, float to,
                                         void* records);
using Build4a5d90Fn = void NFS_THISCALL(void* out, unsigned w0, unsigned w1,
                                        unsigned w2, unsigned w4, unsigned w5,
                                        unsigned w6, unsigned w7, unsigned w8,
                                        unsigned w9, unsigned w10);
using Blend4a5d90Fn = void(void* first, void* second, void* out);

// The matrix of one 0x30-byte record: its words 0..2 and 4..10 go to
// 0x00493FF0 (`ret 0x28`).
void Build4a5d90(void* out, unsigned char* record) {
    ::nfs::CodeAt<Build4a5d90Fn>(0x00493ff0u)(
        out, At<unsigned>(record, 0x0), At<unsigned>(record, 0x4),
        At<unsigned>(record, 0x8), At<unsigned>(record, 0x10),
        At<unsigned>(record, 0x14), At<unsigned>(record, 0x18),
        At<unsigned>(record, 0x1c), At<unsigned>(record, 0x20),
        At<unsigned>(record, 0x24), At<unsigned>(record, 0x28));
}

// A float argument the original also copies onward as a word (`mov`), so
// it is taken as its bits and read as a float only for the arithmetic.
float AsFloat4a5d90(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

}  // namespace

// 0x004A5D90, 289 bytes. The first track samples the window [from, to]
// shifted back by its own start into the records at +0x10 (slot 0x0C,
// `ret 0xC`, the two ends rounded to float), the second by its start into
// the records at +0x14. The records at `index` (0x30 bytes each) of both
// give a matrix (0x00493FF0), the two are blended into +0x30 (0x0049A1A0,
// cdecl: first, second, out), and +0x78 becomes to + length. The tracks,
// starts, index, `to` and `length` are kept at +0x18..+0x28, +0x70 and
// +0x74, copied as words. thiscall, eight stack words, `ret 0x20`.
void NFS_THISCALL BlendTracks_4a5d90(void* self, void* first,
                                     unsigned first_start, void* second,
                                     unsigned second_start, int index,
                                     float from, unsigned to,
                                     unsigned length) {
    Slot4a5d90<Sample4a5d90Fn>(first, 0xc)(
        first, from - AsFloat4a5d90(first_start),
        AsFloat4a5d90(to) - AsFloat4a5d90(first_start),
        At<void*>(self, 0x10));
    Slot4a5d90<Sample4a5d90Fn>(second, 0xc)(
        second, from - AsFloat4a5d90(second_start),
        AsFloat4a5d90(to) - AsFloat4a5d90(second_start),
        At<void*>(self, 0x14));
    alignas(16) float near[16];
    alignas(16) float far[16];
    const unsigned offset = static_cast<unsigned>(index) * 0x30u;
    unsigned char* const tail = At<unsigned char*>(self, 0x14) + offset;
    Build4a5d90(near, At<unsigned char*>(self, 0x10) + offset);
    Build4a5d90(far, tail);
    ::nfs::Named<Blend4a5d90Fn>(&::nfs::anim::TurnBetweenRows_49a1a0)(
        near, far, static_cast<unsigned char*>(self) + 0x30);
    At<float>(self, 0x78) = AsFloat4a5d90(to) + AsFloat4a5d90(length);
    At<int>(self, 0x28) = index;
    At<void*>(self, 0x1c) = second;
    ::nfs::StoreWord(self, 0x20, first_start);
    At<void*>(self, 0x18) = first;
    ::nfs::StoreWord(self, 0x24, second_start);
    ::nfs::StoreWord(self, 0x70, to);
    ::nfs::StoreWord(self, 0x74, length);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a5d90, nfs::anim::BlendTracks_4a5d90);
NFS_DIAGNOSTIC_CODE(0x004a5d90, nfs::anim::BlendTracks_4a5d90);

#endif
