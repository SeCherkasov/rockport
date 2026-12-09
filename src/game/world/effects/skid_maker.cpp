#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/effects/skid_set.h"
#include "game/math/geometry/skidsegment.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/effects/skid_maker.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double Distance3(const float* a, const float* b);
}  // namespace nfs::math



// SkidMaker, zTrack.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Distance72d5a0Fn = long double(const float* a, const float* b);

}  // namespace

// 0x0072F120, 265 bytes. Adds a skid to the maker's current set (+0x00).
// With a nonzero first argument the skid is dropped when the distance from
// a null point (0x0045F340, the original pushes 0; its only caller
// 0x007457AB passes 0 there) is strictly greater than 0x008B277C
// (`test ah,0x41; je` at 0x0072F14E). No set: a new one is made and kept.
// Same kind (+0x30): the segment is added (0x0072B780) and a zero answer
// ends it. Otherwise the last segment's two points (0x00722030 on
// set+0x60+count*16) and its byte at +0x0F times 0x00899DD0 (fstp at
// 0x0072F1DB) start a new set, the old set's maker link is cleared, the
// segment is added to the new one and it becomes current.
// Thiscall, `ret 0x14`.
// Native 0x0072F120: full maker in ECX, five words, void, RET 0x14.
// Keep the incoming binary32 intensity cell at its established width.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SkidMaker::MakeSkid(SkidMaker* self, int check, const float* where,
                                    const float* other, int kind,
                                    float intensity) {
    auto* const skidmaker = self;
    if (check != 0) {
        const long double distance =
            ::nfs::Named<Distance72d5a0Fn>(&::nfs::math::Distance3)(nullptr, where);
        if (distance > Global<const float>(NFS_AT(rdata_008B277C))) {
            return;
        }
    }
    void* set = skidmaker->field_0;
    if (set == nullptr) {
        skidmaker->field_0 = ::nfs::world::SkidSet::Create(
            self, where, other, kind, intensity);
        return;
    }
    if (At<int>(set, 0x30) == kind) {
        if (::nfs::world::SkidSet::AddSegment(
                set, where, other, 0, intensity) == 0) {
            return;
        }
    }
    skidmaker->ContinueInNewSet(where, other, kind, intensity);
}

// A replacement retains the old final points and its rounded intensity.
// Only references to materialized F32 values cross this stage boundary.
void SkidMaker::ContinueInNewSet(const float* where, const float* other, int kind,
                                 const float& intensity) {
    void* const self = this;
    auto* const skidmaker = this;
    void* set = skidmaker->field_0;
    float first[3];
    float second[3];
    ::nfs::math::SkidSegment::ReadPointAndOffset(
        reinterpret_cast<const ::nfs::math::SkidSegment*>(
            static_cast<unsigned char*>(set) +
                (At<unsigned>(set, 0xf0) + 6u) * 16u),
        first, second);
    const unsigned char level =
        At<unsigned char>(set, At<unsigned>(set, 0xf0) * 16u + 0x6fu);
    volatile float weight = static_cast<long double>(static_cast<int>(level)) *
                            Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale));
    void* const maker = At<void*>(set, 0x2c);
    if (maker != nullptr) {
        At<void*>(maker, 0x0) = nullptr;
        At<void*>(set, 0x2c) = nullptr;
    }
    void* const fresh = ::nfs::world::SkidSet::Create(
        self, first, second, kind, weight);
    ::nfs::world::SkidSet::AddSegment(fresh, where, other, 0,
                                                   intensity);
    skidmaker->field_0 = fresh;
}


}  // namespace nfs::world

NFS_BIND_CODE(0x0072f120, nfs::world::SkidMaker::MakeSkid);
NFS_DIAGNOSTIC_CODE(0x0072f120, nfs::world::SkidMaker::MakeSkid);
