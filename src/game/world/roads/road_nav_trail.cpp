#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/memory/runtime_memory.h"
#include "game/world/roads/wroadnav.h"
#include "core/field.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#include "core/fill.h"
#include "core/opaque.h"




namespace nfs::world {
namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(const volatile float& value) {
    return *reinterpret_cast<const volatile RawWord*>(&value);
}
}

namespace updatecookietrail_detail {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Offset(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// `rep movsd`, written as the instruction the original uses.
inline void CopyWords(void* destination, const void* source, unsigned words) {
    void* to = destination;
    const void* from = source;
    unsigned count = words;
    __asm__ __volatile__("rep movsl"
                         : "+D"(to), "+S"(from), "+c"(count)
                         :
                         : "memory");
}

}  // namespace updatecookietrail_detail

// 0x0076EC70: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::UpdateCookieTrail(unsigned thresholdWord) {
    using namespace updatecookietrail_detail;
    if (this->field_50 == 0) {
        return;
    }
    if (trailEnabled == 0) {
        return;
    }
    void* const ring = this->cookieTrail;
    if (ring == nullptr) {
        return;
    }

    // The 0.0 pushed before the gates, and what the sample carries when the
    // ring is empty.
    float reach = NFS_OBJ(sharedFloatZero);

    const int occupied = At<int>(ring, 0x00);
    if (occupied != 0) {
        unsigned char* const head =
            Offset(ring, At<unsigned>(ring, 0x04) * 0x40u);

        float delta[3];
        delta[0] = this->position[0] - At<float>(head, 0x40);
        delta[1] = this->position[1] - At<float>(head, 0x44);
        delta[2] = this->position[2] - At<float>(head, 0x48);

        const long double span = math::LengthOf_410180(delta);
        // The native threshold comparison follows the length callback.
        const volatile unsigned thresholdCapture = thresholdWord;
        if (!(span >= __builtin_bit_cast(float, thresholdCapture))) {
            return;
        }

        const long double along =
            static_cast<long double>(delta[0]) * At<float>(head, 0x20) +
            static_cast<long double>(delta[2]) * At<float>(head, 0x24);
        if (along < NFS_OBJ(rdata_00895C44)) {
            // 0x0076E320 -- thiscall, no stack arguments.
            ClearCookieTrail();
        }

        reach = static_cast<float>(span);
    }

    alignas(4) unsigned char frame[0x40];

    At<float>(frame, 0x18) = reach;
    ::nfs::StoreWord(frame, 0x1c, this->field_94);
    ::nfs::StoreWord(frame, 0x28, 0u);
    ::nfs::StoreWord(frame, 0x30, ReadWord(this->position[0]));
    ::nfs::StoreWord(frame, 0x34, ReadWord(this->position[1]));
    ::nfs::StoreWord(frame, 0x38, ReadWord(this->position[2]));

    const unsigned short packed = static_cast<unsigned short>(
        ((static_cast<unsigned>(segmentEnd) & 0x1u) << 15) |
        (static_cast<unsigned short>(this->segmentIndex) & 0x7fffu));
    At<unsigned short>(frame, 0x3e) = packed;

    // 0x00764C20 -- thiscall on the frame, `ret 0x4`. Its one stack argument is
    // a float, moved there as a word by the original and moved as a word here.
    reinterpret_cast<NavCookie*>(frame)->SetSegmentParameter(ReadWord(this->segmentProgress));

    ::nfs::StoreWord(frame, 0x00, ReadWord(firstLaneEdge[0]));
    const float firstX = static_cast<float>(
        static_cast<long double>(At<float>(frame, 0x00)) -
        At<float>(frame, 0x30));

    ::nfs::StoreWord(frame, 0x04, ReadWord(firstLaneEdge[2]));
    const float firstY = static_cast<float>(
        static_cast<long double>(At<float>(frame, 0x04)) -
        At<float>(frame, 0x38));

    ::nfs::StoreWord(frame, 0x08, ReadWord(secondLaneEdge[0]));
    const float secondX = static_cast<float>(
        static_cast<long double>(At<float>(frame, 0x08)) -
        At<float>(frame, 0x30));

    ::nfs::StoreWord(frame, 0x0c, ReadWord(secondLaneEdge[2]));
    const float secondY = static_cast<float>(
        static_cast<long double>(At<float>(frame, 0x0c)) -
        At<float>(frame, 0x38));

    float normal[2];
    normal[1] = static_cast<float>(static_cast<long double>(secondX) - firstX);
    normal[0] = -static_cast<float>(static_cast<long double>(secondY) - firstY);

    math::NormalisePlanar(&At<float>(frame, 0x10), normal);

    At<float>(frame, 0x20) = static_cast<float>(
        static_cast<long double>(At<float>(frame, 0x14)) * firstX -
        static_cast<long double>(firstY) * At<float>(frame, 0x10));
    At<float>(frame, 0x24) = static_cast<float>(
        static_cast<long double>(At<float>(frame, 0x14)) * secondX -
        static_cast<long double>(secondY) * At<float>(frame, 0x10));

    if (occupied == 0) {
        CopyWords(&currentCookie, frame, 0x10);
    }

    void* const target = this->cookieTrail;
    if (At<int>(target, 0x00) == At<int>(target, 0x08)) {
        const int stepped = this->field_4 - 1;
        this->field_4 = (stepped < 0) ? 0 : stepped;
    }

    // 0x00769900 -- thiscall on the ring, `ret 0x4`.
    static_cast<CookieTrail*>(target)->Push(*reinterpret_cast<const NavCookie*>(frame));
}

namespace setcookietrail_detail {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

// 0x0076E2D0. Sets a flag byte at self[0x55]; if the flag is non-zero and
// self[8] has not been allocated yet, lazily allocates a 0x810-byte block
// through the relay at 0x00652AD0 (bypassed straight to its target,
// 0x007C66D0) and seeds three header fields in it.
}  // namespace setcookietrail_detail

// 0x0076E2D0: preserved physical contract is in road_nav_entries.cpp.
void WRoadNav::SetCookieTrail(unsigned char flag) {
    using namespace setcookietrail_detail;
    if (flag != 0u) {
        if (cookieTrail == nullptr) {
            CookieTrail* const block = static_cast<CookieTrail*>(::nfs::memory::runtime::Allocate(0x810u));
            if (block != nullptr) {
                block->Initialize(32);
                auto& storage = *static_cast<volatile WRoadNav*>(this);
                storage.trailEnabled = flag;
                storage.cookieTrail = block;
                return;
            }
            cookieTrail = nullptr;
        }
    }
    trailEnabled = flag;
}

namespace closestcookieahead_detail {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(self) +
                                       offset);
}

// 0x0076EED0. Which record of the run the point crosses, taken as the step at
// which the signed distance along the record's own axis changes sign.
//
// The run is given directly when the second argument is not null -- sixty-four
// bytes to the record, from the argument itself. Otherwise it is a ring buffer
// hanging off +8 of the object, and the index has to be wrapped: by the count
// at +0 while the ring is not yet full, and by the count at +8 around the write
// cursor at +4 once it is. The records then start sixteen bytes into it.
//
// The first step is special: it has no previous dot product to change sign
// against, so it counts as a crossing whenever its own dot product is negative.
// After that a crossing is a product of two consecutive dots below zero, and of
// several crossings the nearest one wins -- except that the very first crossing
// found is taken whatever its distance, because the running best is still the
// -1.0 it was seeded with and nothing is nearer than that.
//
// The fourth argument is not read anywhere in the body; the operand of `ret`
// says it is there all the same.
}  // namespace closestcookieahead_detail

// 0x0076EED0: preserved physical contract is in road_nav_entries.cpp.
int WRoadNav::ClosestCookieAhead(const void* point, void* records, int count, unsigned unused) {
    using namespace closestcookieahead_detail;
    int found = -1;
    float best = -1.0f;
    if (count <= 0) {
        return found;
    }

    float at_x;
    float at_z;
    ::nfs::StoreWord(&at_x, 0, At<unsigned>(point, 0));
    ::nfs::StoreWord(&at_z, 0, At<unsigned>(point, 8));

    float previous = 0.0f;
    for (int step = 0; step < count; ++step) {
        const unsigned char* record;
        if (records != nullptr) {
            record = static_cast<unsigned char*>(records) + step * 0x40;
        } else {
            record = reinterpret_cast<const unsigned char*>(
                this->cookieTrail->NthOldest(static_cast<unsigned>(step)));
        }

        const float away_x =
            static_cast<float>(static_cast<long double>(at_x) -
                               At<float>(record, 0x30));
        const float away_z =
            static_cast<float>(static_cast<long double>(at_z) -
                               At<float>(record, 0x38));

        const long double along =
            static_cast<long double>(away_z) * At<float>(record, 0x14) +
            static_cast<long double>(away_x) * At<float>(record, 0x10);
        const long double distance =
            static_cast<long double>(away_x) * away_x +
            static_cast<long double>(away_z) * away_z;

        if (step == 0) {
            if (along < 0.0f) {
                best = static_cast<float>(distance);
                found = 0;
            }
        } else if (along * previous < 0.0f) {
            if (found < 0 || distance < best) {
                best = static_cast<float>(distance);
                found = step;
            }
        }
        previous = static_cast<float>(along);
    }
    return found;
}

namespace cookiecutter_detail {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

// 0x00765CC0. One edge of a region moved to where a point asks it to be, but
// only if the point stands across the region's own axis within the span the
// caller allows. The test is the cross product of the offset with the axis,
// clamped between the two edges widened by the span: the clamp changing it at
// all means the point is outside, and nothing is moved.
//
// Which edge moves is the caller's byte. The far edge is pushed out to no less
// than the near edge plus a clearance -- a tenth when the object at ecx says
// one, otherwise a whole unit -- and the near edge is pulled in to no more
// than the far edge less that same clearance.
//
// Two of the object's fields are read into stack slots at the very start and
// those slots are then written over with the answer, because the call below
// rewrites the object from +0x08 or +0x00 and would take the fields with it.
}  // namespace cookiecutter_detail

// 0x00765CC0: preserved physical contract is in road_nav_entries.cpp.
unsigned char WRoadNav::CookieCutter(void* region, const void* point, unsigned spanWord, unsigned char pushFar, unsigned mark) {
    using namespace cookiecutter_detail;
    const float alongX = At<float>(region, 0x10);
    const float alongZ = At<float>(region, 0x14);
    const float heldNear = At<float>(region, 0x20);
    const float heldFar = At<float>(region, 0x24);

    const float across = static_cast<float>(
        (Wide(At<float>(point, 0x00)) - At<float>(region, 0x30)) * alongZ -
        (Wide(At<float>(point, 0x08)) - At<float>(region, 0x38)) * alongX);

    const volatile unsigned spanCapture = spanWord;
    const float span = __builtin_bit_cast(float, spanCapture);
    const float upper = static_cast<float>(Wide(heldFar) + span);
    const long double lower = Wide(heldNear) - span;

    long double held = across > lower ? static_cast<long double>(across) : lower;
    if (upper < held) {
        held = upper;
    }
    if (!(across == held)) {
        return 0;
    }

    At<unsigned>(region, 0x28) = At<unsigned>(region, 0x28) | (mark | 1u);

    float origin[2];
    origin[0] = At<float>(region, 0x30);
    origin[1] = At<float>(region, 0x38);
    float heading[2];
    heading[0] = alongZ;
    heading[1] = -alongX;

    const float clearance = this->navigationMode == 1 ? Constant(NFS_AT_INT(earlySharedFloat0p1))
                                                     : Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

    if (pushFar != 0) {
        const float pushed = static_cast<float>(Wide(across) - span);
        const long double wanted = Wide(clearance) + heldNear;
        const float placed = wanted > pushed ? static_cast<float>(wanted)
                                             : pushed;
        ::nfs::CodeAt<void(void*, const float*, const float*, float)>(0x0045f610u)(static_cast<unsigned char*>(region) + 0x08, origin,
                        heading, placed);
        At<float>(region, 0x24) = placed;
        return 1;
    }

    const float pulled = static_cast<float>(Wide(across) + span);
    const long double wanted = Wide(heldFar) - clearance;
    const float placed =
        wanted < pulled ? static_cast<float>(wanted) : pulled;
    static_cast<void>(
        ::nfs::CodeAt<float*(float*, const float*, const float*, float)>(0x0045f610u)(static_cast<float*>(region), origin, heading, placed));
    At<float>(region, 0x20) = placed;
    return 1;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0076e320: the navigator cursor resets even without an attached ring.
void WRoadNav::ClearCookieTrail() {
    CookieTrail* const trail = cookieTrail;
    if (trail != nullptr) trail->Clear();
    field_4 = 0;
}

// 0x00765850: attachment publishes the pointer before the enabled byte.
void WRoadNav::AttachCookieTrail(CookieTrail* trail) {
    const unsigned char enabled = trail != nullptr ? 1 : 0;
    auto& storage = *static_cast<volatile WRoadNav*>(this);
    storage.cookieTrail = trail;
    storage.trailEnabled = enabled;
}
}  // namespace nfs::world
